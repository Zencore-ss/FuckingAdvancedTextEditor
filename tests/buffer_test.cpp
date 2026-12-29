#include "buffer.h"

#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sys/resource.h>

static std::string read_file(const std::filesystem::path& path) {
    std::ifstream stream(path);
    return {std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>()};
}

static bool test_save(const std::filesystem::path& dir) {
    const auto target = dir / "document";
    const auto tmp = dir / "document.fate.tmp";
    std::ofstream(target) << "original";
    using Perms = std::filesystem::perms;
    constexpr auto original_mode = Perms::owner_all | Perms::group_read | Perms::group_exec;
    std::filesystem::permissions(target, original_mode);
    Buffer buf;
    buf.filename = target.string();
    buf.lines = {"edited", "contents"};
    buf.modified = true;

    // Force an error when a buffered write is flushed on close.
    struct rlimit limits {};
    if (getrlimit(RLIMIT_FSIZE, &limits) != 0) return false;
    auto small = limits;
    small.rlim_cur = 3;
    auto previous = std::signal(SIGXFSZ, SIG_IGN);
    if (previous == SIG_ERR || setrlimit(RLIMIT_FSIZE, &small) != 0) return false;
    const bool saved = buf.save();
    if (setrlimit(RLIMIT_FSIZE, &limits) != 0) return false;
    std::signal(SIGXFSZ, previous);
    if (saved || !buf.modified || read_file(target) != "original" ||
        std::filesystem::exists(tmp)) return false;

    // A failed Save As must leave the previous name and edits intact.
    std::filesystem::create_directory(dir / "directory");
    if (buf.save((dir / "directory").string()) || buf.filename != target ||
        !buf.modified || std::filesystem::exists(dir / "directory.fate.tmp")) return false;

    std::ofstream(tmp) << "in use";
    if (buf.save() || read_file(tmp) != "in use" || !buf.modified ||
        read_file(target) != "original") return false;
    std::filesystem::remove(tmp);
    if (!buf.save() || buf.modified || read_file(target) != "edited\ncontents" ||
        std::filesystem::status(target).permissions() != original_mode) return false;
    const auto fresh = dir / "new-file";
    if (!buf.save(fresh.string())) return false;
    const auto mode = std::filesystem::status(fresh).permissions();
    return (mode & (Perms::group_all | Perms::others_all)) == Perms::none;
}

static bool test_links(const std::filesystem::path& dir) {
    const auto target = dir / "link-target";
    const auto symlink = dir / "symlink";
    const auto hardlink = dir / "hardlink";
    std::ofstream(target) << "original";
    std::filesystem::create_symlink(target, symlink);
    Buffer buf;
    if (!buf.load(symlink.string())) return false;
    buf.insert_char('x');
    if (buf.save() || !buf.modified || !std::filesystem::is_symlink(symlink) ||
        read_file(target) != "original") return false;
    std::filesystem::create_hard_link(target, hardlink);
    if (buf.save(hardlink.string()) || buf.save(target.string()) ||
        !buf.modified || read_file(target) != "original" ||
        !std::filesystem::equivalent(target, hardlink)) return false;
    if (buf.load((dir / "directory").string()) || buf.line() != "xoriginal") return false;
    return true;
}

static bool test_line_endings(const std::filesystem::path& dir) {
    const auto target = dir / "line-endings";
    for (const std::string original : {"", "a", "a\n", "a\r\n", "\n", "\r\n",
                                       "a\r\nb\nc\r\n", "a\r", "a\r\n\r\n"}) {
        std::ofstream(target, std::ios::binary) << original;
        Buffer buf;
        if (!buf.load(target.string()) || !buf.save() ||
            read_file(target) != original) return false;
    }
    std::ofstream(target, std::ios::binary) << "a\r\nb\nc";
    Buffer buf;
    if (!buf.load(target.string())) return false;
    buf.move_line_end();
    buf.push_undo();
    buf.insert_newline();
    buf.insert_char('x');
    if (!buf.save() || read_file(target) != "a\r\nx\r\nb\nc") return false;
    if (!buf.undo() || !buf.save() || read_file(target) != "a\r\nb\nc") return false;
    if (!buf.redo() || !buf.save() || read_file(target) != "a\r\nx\r\nb\nc") return false;
    buf.move_line_start();
    buf.backspace();
    if (!buf.save() || read_file(target) != "ax\r\nb\nc") return false;
    buf.cut_line();
    return buf.save() && read_file(target) == "b\nc";
}

static bool test_tools() {
    Buffer buf;
    buf.lines = {"    code \t", "    more", "  "};
    const auto original = buf.lines;
    buf.cx = 8;
    if (!buf.apply_tool(TextTool::Entab, 4) || buf.lines[0] != "\tcode \t" ||
        buf.lines[1] != "\tmore" || buf.cx != 5 || !buf.modified) return false;
    if (buf.apply_tool(TextTool::Entab, 4) || buf.undo_stack.size() != 1) return false;
    if (!buf.undo() || buf.lines != original || buf.cx != 8 || !buf.redo()) return false;
    if (!buf.apply_tool(TextTool::Detab, 4) || buf.lines[0] != "    code    " ||
        buf.cx != 8) return false;
    buf.move_file_end();
    if (!buf.apply_tool(TextTool::Trim, 4) || buf.lines[0] != "    code" ||
        !buf.line().empty() || buf.cx != 0) return false;
    return buf.undo() && buf.line() == "  " && buf.cx == 2;
}

static bool test_utf8_cursor() {
    Buffer buf;
    buf.lines = {u8"aé界b", u8"é"};
    buf.move_right();
    buf.move_right();
    if (buf.cx != 3) return false;
    buf.move_right();
    if (buf.cx != 6) return false;
    buf.backspace();
    if (buf.cx != 3 || buf.line() != u8"aéb") return false;
    buf.move_left();
    buf.delete_char();
    if (buf.cx != 1 || buf.line() != "ab") return false;
    buf.move_down();
    return buf.cx == 0 && buf.line() == u8"é";
}

static bool test_hard_wrap_cursor() {
    for (int pos : {3, 8, 12}) {
        Buffer buf;
        buf.lines = {"01234567 abcdef"};
        buf.cx = pos;
        buf.push_undo();
        buf.hard_wrap(8);
        if (buf.lines != std::vector<std::string>{"01234567", "abcdef"} ||
            buf.cy != (pos > 8 ? 1 : 0) ||
            buf.cx != (pos > 8 ? pos - 9 : pos) ||
            !buf.undo() || buf.line() != "01234567 abcdef" || buf.cx != pos)
            return false;
    }
    return true;
}

static bool test_multiline_paste(const std::filesystem::path& dir) {
    const auto target = dir / "paste";
    std::ofstream(target, std::ios::binary) << "prefixsuffix\r\nnext";
    Buffer buf;
    if (!buf.load(target.string())) return false;
    buf.cx = 6;
    const std::string paste = u8"  one\r\n\t two\n    é界\n";
    buf.insert_text(paste);
    const auto expected = "prefix" + paste + "suffix\r\nnext";
    if (buf.cy != 3 || buf.cx != 0 || buf.undo_stack.size() != 1 ||
        !buf.save() || read_file(target) != expected) return false;
    if (!buf.undo() || buf.cy != 0 || buf.cx != 6 ||
        !buf.save() || read_file(target) != "prefixsuffix\r\nnext") return false;
    if (!buf.redo() || !buf.save() || read_file(target) != expected) return false;
    buf.insert_text("");
    return buf.undo_stack.size() == 1;
}

static bool test_regions(const std::filesystem::path& dir) {
    const auto target = dir / "region";
    const std::string original = u8"aaé\r\nmiddle\rraw\nzz界\n";
    std::ofstream(target, std::ios::binary) << original;
    Buffer buf;
    if (!buf.load(target.string())) return false;
    // Reverse a region spanning UTF-8, mixed separators, and a literal CR.
    buf.cy = 2; buf.cx = 2;
    if (!buf.toggle_mark() || buf.copy_region() || buf.cut_region() || buf.delete_region() ||
        buf.modified || !buf.undo_stack.empty()) return false;
    buf.cy = 0; buf.cx = 2;
    const auto region = buf.marked_region();
    if (!region || !(region->first == TextPosition{0, 2}) ||
        !(region->last == TextPosition{2, 2}) || !buf.copy_region() ||
        buf.has_mark() || buf.modified || !buf.undo_stack.empty()) return false;
    if (buf.clipboard.lines != std::vector<std::string>{u8"é", "middle\rraw", "zz"} ||
        buf.clipboard.endings != std::vector<std::string>{"\r\n", "\n"}) return false;
    buf.toggle_mark();
    buf.cy = 2; buf.cx = 2;
    if (!buf.cut_region() || buf.has_mark() || buf.undo_stack.size() != 1 ||
        buf.cy != 0 || buf.cx != 2 || !buf.save() || read_file(target) != u8"aa界\n") return false;
    if (!buf.paste_clip() || buf.undo_stack.size() != 2 || !buf.save() ||
        read_file(target) != original || buf.cy != 2 || buf.cx != 2) return false;
    if (!buf.undo() || !buf.save() || read_file(target) != u8"aa界\n" ||
        !buf.redo() || !buf.save() || read_file(target) != original) return false;

    // Delete without changing the clipboard; selected final newline is data.
    const auto clip = buf.clipboard.lines;
    buf.move_file_start();
    buf.toggle_mark();
    buf.move_file_end();
    if (!buf.delete_region() || buf.lines != std::vector<std::string>{""} ||
        !buf.line_endings.empty() || buf.clipboard.lines != clip ||
        !buf.undo() || !buf.save() || read_file(target) != original) return false;

    // Preserve linewise semantics, including an empty copied line.
    buf.move_file_end();
    buf.copy_line();
    if (!buf.paste_clip() || !buf.clipboard.linewise ||
        !buf.save() || read_file(target) != original + "\r\n") return false;
    buf.move_file_start();
    buf.toggle_mark();
    buf.move_right();
    buf.insert_char('q');
    return !buf.has_mark();
}

static bool test_indentation() {
    Buffer buf;
    buf.lines = {u8"  é", "\talpha", "last", ""};
    buf.line_endings = {"\r\n", "\n", "\r\n"};
    const auto original = buf.lines;
    const auto endings = buf.line_endings;
    // Reverse, partial-line selection ending at column zero: exclude "last".
    buf.cy = 2; buf.cx = 0;
    buf.toggle_mark();
    buf.cy = 0; buf.cx = 2;
    if (!buf.indent_lines(false, 4, true) ||
        buf.lines != std::vector<std::string>{u8"      é", "    \talpha", "last", ""} ||
        buf.line_endings != endings || buf.cx != 6 || !buf.mark ||
        !(buf.mark.value() == TextPosition{2, 0}) || buf.undo_stack.size() != 1) return false;
    if (!buf.indent_lines(true, 4, true) || buf.lines != original || buf.cx != 2 ||
        !buf.has_mark() || buf.undo_stack.size() != 2 || buf.line_endings != endings) return false;
    if (!buf.undo() || buf.has_mark() || buf.cx != 6 || !buf.redo() || buf.lines != original)
        return false;
    buf.cy = 2; buf.cx = 2;
    if (!buf.indent_lines(false, 4, false) || buf.line() != "\tlast" || buf.cx != 3 ||
        !buf.indent_lines(true, 4, false) || buf.line() != "last" || buf.cx != 2) return false;
    const auto count = buf.undo_stack.size();
    if (buf.indent_lines(true, 4, true) || buf.undo_stack.size() != count) return false;
    // A mixed indentation prefix must never remove non-whitespace bytes.
    buf.lines[2] = "  \t  code"; buf.cx = 3;
    return buf.indent_lines(true, 4, true) && buf.line() == "  code" && buf.cx == 0 &&
           buf.line_endings == endings;
}

int main() {
    if (!test_tools() || !test_utf8_cursor() || !test_hard_wrap_cursor() || !test_indentation()) {
        std::cerr << "FAIL: buffer tools, cursor or undo\n";
        return 1;
    }
    char pattern[] = "/tmp/fate-buffer-test-XXXXXX";
    const char* dir = mkdtemp(pattern);
    if (!dir) return 1;
    const bool ok = test_save(dir) && test_line_endings(dir) && test_links(dir) && test_multiline_paste(dir) && test_regions(dir);
    std::filesystem::remove_all(dir);
    if (!ok) std::cerr << "FAIL: atomic save, line endings or failed write handling\n";
    return ok ? 0 : 1;
}
