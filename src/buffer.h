#pragma once
#include <optional>
#include <string>
#include <vector>

enum class TextTool { Entab, Detab, Trim, MarkRegion, Indent, Unindent };

struct TextPosition {
    int line, byte;
    bool operator<(const TextPosition& other) const {
        return line < other.line || (line == other.line && byte < other.byte);
    }
    bool operator==(const TextPosition& other) const {
        return line == other.line && byte == other.byte;
    }
};

struct TextRegion {
    TextPosition first, last; // Half-open: the cursor is an insertion boundary.
    bool contains(TextPosition pos) const { return !(pos < first) && pos < last; }
};

struct Buffer {
    struct Clipboard {
        bool linewise = false;
        std::vector<std::string> lines;
        std::vector<std::string> endings;
    };
    struct Snapshot {
        std::vector<std::string> lines;
        std::vector<std::string> line_endings;
        int cy, cx;
    };

    std::vector<std::string> lines{""};
    // One delimiter between each pair of lines; a final empty line preserves EOF newline.
    std::vector<std::string> line_endings;
    std::string preferred_line_ending = "\n";
    int  cy = 0, cx = 0;    // cursor (line, byte col)
    int  top = 0;           // scroll
    int  wrap_offset = 0;   // first visible display column of the top wrapped line
    int  left = 0;          // horizontal scroll, in display cells
    bool modified = false;
    std::string filename;
    Clipboard clipboard;
    std::optional<TextPosition> mark;
    bool has_mark() const { return mark.has_value(); }
    bool toggle_mark();
    void clear_mark() { mark.reset(); }
    std::optional<TextRegion> marked_region() const;
    bool copy_region();
    bool cut_region();
    bool delete_region();

    std::vector<Snapshot> undo_stack;
    std::vector<Snapshot> redo_stack;

    std::string& line() { return lines[cy]; }
    int  num_lines() const { return (int)lines.size(); }

    bool load(const std::string& path);
    bool save(const std::string& path = "");

    void push_undo();
    bool undo();
    bool redo();
    bool apply_tool(TextTool tool, int tab_width);
    bool indent_lines(bool remove, int tab_width, bool expand_tab);

    void insert_char(int ch);
    void insert_text(const std::string& text);
    void insert_newline();
    void hard_wrap(int width);
    void normalize_line_endings();
    void backspace();
    void delete_char();
    void copy_line();
    bool cut_line();
    bool paste_clip();

    void move_up();    void move_down();
    void move_left();  void move_right();
    void move_word_left(); void move_word_right();
    void move_line_start(); void move_line_end();
    void move_file_start(); void move_file_end();

private:
    Clipboard capture_region(const TextRegion& region) const;
    void insert_fragment(const std::vector<std::string>& parts,
                         const std::vector<std::string>& endings);
};
