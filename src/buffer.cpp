#include "buffer.h"
#include <algorithm>
#include <fstream>
#include <cstdio>
#include <cerrno>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

static const size_t kUndoLimit = 1000;

void Buffer::push_undo() {
    undo_stack.push_back({lines, cy, cx});
    if (undo_stack.size() > kUndoLimit) undo_stack.erase(undo_stack.begin());
    redo_stack.clear();
}

bool Buffer::undo() {
    if (undo_stack.empty()) return false;
    redo_stack.push_back({lines, cy, cx});
    const Snapshot& s = undo_stack.back();
    lines = s.lines;
    cy = s.cy;
    cx = s.cx;
    undo_stack.pop_back();
    modified = true;
    return true;
}

bool Buffer::redo() {
    if (redo_stack.empty()) return false;
    undo_stack.push_back({lines, cy, cx});
    const Snapshot& s = redo_stack.back();
    lines = s.lines;
    cy = s.cy;
    cx = s.cx;
    redo_stack.pop_back();
    modified = true;
    return true;
}

bool Buffer::apply_tool(TextTool tool, int tab_width) {
    if (tab_width < 1) return false;
    bool changed = false;
    for (int row = 0; row < num_lines(); ++row) {
        auto& text = lines[row];
        std::string replacement;
        int new_cx = cx;
        if (tool == TextTool::Trim) {
            const auto end = text.find_last_not_of(" \t");
            replacement = end == std::string::npos ? "" : text.substr(0, end + 1);
        } else if (tool == TextTool::Detab) {
            if (text.find('\t') == std::string::npos) continue;
            for (size_t i = 0; i < text.size(); ++i) {
                if (text[i] == '\t')
                    replacement.append(tab_width - replacement.size() % tab_width, ' ');
                else
                    replacement += text[i];
                if (row == cy && static_cast<int>(i) + 1 == cx)
                    new_cx = static_cast<int>(replacement.size());
            }
        } else {
            int prefix = 0, col = 0;
            for (char c : text) {
                if (c != ' ' && c != '\t') break;
                col += c == ' ' ? 1 : tab_width - col % tab_width;
                ++prefix;
            }
            replacement.append(col / tab_width, '\t');
            replacement.append(col % tab_width, ' ');
            const int indent = static_cast<int>(replacement.size());
            new_cx = cx >= prefix ? cx - prefix + indent : std::min(cx, indent);
            replacement += text.substr(prefix);
        }
        if (replacement == text) continue;
        // Take exactly one snapshot, immediately before the first actual edit.
        if (!changed) push_undo();
        changed = true;
        text = std::move(replacement);
        if (row == cy) cx = std::min(new_cx, static_cast<int>(text.size()));
    }
    if (changed) modified = true;
    return changed;
}

bool Buffer::load(const std::string& path) {
    struct stat st;
    if (stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) return false;
    std::ifstream f(path);
    if (!f) return false;
    lines.clear();
    std::string l;
    while (std::getline(f, l)) {
        if (!l.empty() && l.back() == '\r') l.pop_back();
        lines.push_back(l);
    }
    if (lines.empty()) lines.push_back("");
    filename = path;
    cy = cx = top = wrap_offset = left = 0;
    modified = false;
    undo_stack.clear();
    redo_stack.clear();
    return true;
}

bool Buffer::save(const std::string& path) {
    std::string target = path.empty() ? filename : path;
    if (target.empty()) return false;
    struct stat existing {};
    const bool found = lstat(target.c_str(), &existing) == 0;
    if (!found && errno != ENOENT) return false;
    std::string tmp = target + ".fate.tmp";
    // Never truncate an existing file (or follow a link) at the staging path.
    const int fd = open(tmp.c_str(), O_WRONLY | O_CREAT | O_EXCL, S_IRUSR | S_IWUSR);
    if (fd < 0) return false;
    std::FILE* f = fdopen(fd, "w");
    if (!f) {
        const int error = errno;
        close(fd);
        std::remove(tmp.c_str());
        errno = error;
        return false;
    }
    bool ok = true;
    for (size_t i = 0; i < lines.size() && ok; ++i) {
        const auto& line_text = lines[i];
        ok = std::fwrite(line_text.data(), 1, line_text.size(), f) == line_text.size();
        if (ok && i + 1 < lines.size()) ok = std::fputc('\n', f) != EOF;
    }
    // Stage privately. Restore ordinary access bits only after a full write.
    if (ok && (std::ferror(f) || std::fflush(f) != 0)) ok = false;
    if (ok && found && S_ISREG(existing.st_mode)) {
        const mode_t access_bits = existing.st_mode & (S_IRWXU | S_IRWXG | S_IRWXO);
        if (fchmod(fd, access_bits) != 0) ok = false;
    }
    // Closing the stream can still report a delayed error.
    if (std::fclose(f) != 0) ok = false;
    if (!ok || std::rename(tmp.c_str(), target.c_str()) != 0) {
        const int error = errno;
        std::remove(tmp.c_str());
        errno = error;
        return false;
    }
    filename = target;
    modified = false;
    return true;
}

void Buffer::insert_char(int ch) {
    if (ch == '\n' || ch == '\r') { insert_newline(); return; }
    std::string& l = line();
    if (cx > (int)l.size()) cx = l.size();
    l.insert(l.begin() + cx, (char)ch);
    cx++;
    modified = true;
}

void Buffer::insert_newline() {
    std::string& l = line();
    if (cx > (int)l.size()) cx = l.size();
    std::string right = l.substr(cx);
    l.resize(cx);
    lines.insert(lines.begin() + cy + 1, right);
    cy++;
    cx = 0;
    modified = true;
}

void Buffer::backspace() {
    if (cx > 0) {
        line().erase(cx - 1, 1);
        cx--;
        modified = true;
    } else if (cy > 0) {
        cx = (int)lines[cy - 1].size();
        lines[cy - 1] += lines[cy];
        lines.erase(lines.begin() + cy);
        cy--;
        modified = true;
    }
}

void Buffer::delete_char() {
    std::string& l = line();
    if (cx < (int)l.size()) {
        l.erase(cx, 1);
        modified = true;
    } else if (cy + 1 < (int)lines.size()) {
        lines[cy] += lines[cy + 1];
        lines.erase(lines.begin() + cy + 1);
        modified = true;
    }
}

void Buffer::cut_line() {
    clipboard = lines[cy];
    if (lines.size() == 1) {
        lines[0].clear();
        cx = 0;
        modified = true;
        return;
    }
    lines.erase(lines.begin() + cy);
    if (cy >= (int)lines.size()) cy = lines.size() - 1;
    cx = 0;
    modified = true;
}

void Buffer::paste_clip() {
    if (clipboard.empty()) return;
    lines.insert(lines.begin() + cy + 1, clipboard);
    cy++;
    cx = 0;
    modified = true;
}

void Buffer::move_up() {
    if (cy > 0) cy--;
    if (cx > (int)line().size()) cx = line().size();
}
void Buffer::move_down() {
    if (cy + 1 < (int)lines.size()) cy++;
    if (cx > (int)line().size()) cx = line().size();
}
void Buffer::move_left() {
    if (cx > 0) cx--;
    else if (cy > 0) { cy--; cx = line().size(); }
}
void Buffer::move_right() {
    if (cx < (int)line().size()) cx++;
    else if (cy + 1 < (int)lines.size()) { cy++; cx = 0; }
}
void Buffer::move_word_left() {
    if (cx == 0) { if (cy > 0) { cy--; cx = line().size(); } return; }
    std::string& l = line();
    while (cx > 0 && l[cx - 1] == ' ') cx--;
    while (cx > 0 && l[cx - 1] != ' ') cx--;
}
void Buffer::move_word_right() {
    std::string& l = line();
    if (cx >= (int)l.size()) {
        if (cy + 1 < (int)lines.size()) { cy++; cx = 0; }
        return;
    }
    while (cx < (int)l.size() && l[cx] != ' ') cx++;
    while (cx < (int)l.size() && l[cx] == ' ') cx++;
}
void Buffer::move_line_start() { cx = 0; }
void Buffer::move_line_end()   { cx = line().size(); }
void Buffer::move_file_start() { cy = cx = 0; }
void Buffer::move_file_end()   { cy = lines.size() - 1; cx = line().size(); }
