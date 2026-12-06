/**
 *  @header4iode
 *
 *  Functions to manage Table objects.*  
 */
#include "api/iode_scr4.h"
#include "scr4/strs/s_prost.h"

#include "api/pch.h"
#include "api/b_errors.h"
#include "api/k_super.h"
#include "api/k_lang.h"
#include "api/lec/lec.h"
#include "api/objs/objs.h"
#include "api/objs/pack.h"
#include "api/objs/comments.h"
#include "api/objs/tables.h"
#include "api/print/print.h"
#include "api/utils/buf.h"
#include "api/report/undoc/undoc.h"
#include "api/computed_table/computed_table.h"

bool debug_unpack = false;
bool debug_pack = false;

// ========================= TableCell methods ========================= //

// If quotes is true, the content is returned between double quotes.
std::string TableCell::get_content(const bool quotes) const
{
    if(get_type() == TABLE_CELL_LEC)
    {
        const Identity* idt = identity();
        if(!idt)
            return "";
        else
            return idt->get_lec();
    }
    else
    {
        const std::string& content = text();
        if(content.empty())
            return "";
        std::string _content_ = content;
        if(quotes) 
            _content_ = '\"' + _content_ + '\"';
        return _content_;
    }
}

void TableCell::set_text(const std::string& text)
{
    // the cell becomes a TABLE_CELL_STRING cell (deletes the Identity object of a LEC cell)
    value = std::string("");

    // alignment rules:
    // - TABLE_CELL_LEFT if previously TABLE_CELL_DECIMAL
    // - TABLE_CELL_CENTER if the text contains the char '#' indicating
    //   a time period (col title).
    if(get_align() == TABLE_CELL_DECIMAL)
        set_align(TABLE_CELL_LEFT);
    if(text.find('#') != std::string::npos) 
        set_align(TABLE_CELL_CENTER);

    if(text.empty())
        return;

    std::string _text_ = text;

    // remove the leading and trailing double quotes
    if(_text_.front() == '\"')
        _text_.erase(0, 1);
    if(!_text_.empty() && _text_.back() == '\"')
        _text_.pop_back();

    value = _text_;
}

void TableCell::set_lec(const std::string& lec)
{
    // the cell becomes an empty TABLE_CELL_LEC cell
    value = std::unique_ptr<Identity>(nullptr);

    if(lec.empty())
        return;

    try
    {
        value = std::make_unique<Identity>(lec);
    }
    catch(std::exception& e)
    {
        kwarning(e.what());
        value = std::unique_ptr<Identity>(nullptr);
    }
}

// Rule: If the content starts with a double quotes, we assume it is a string cell. 
//       Otherwise, it is a LEC cell.
void TableCell::set_content(const std::string& content)
{
    if(content.starts_with('\"'))
        set_text(content);
    else
        set_lec(content);
}

// -------- PRINT DEF --------

/**
 *  Print a TABLE cell optionally on several columns.
 *  
 *  @param [in] nb_columns int   number of columns occupied by the cell
 *  @return                bool  true if successful, false otherwise
 */
void TableCell::start_print(int straddle) const
{
    char align = 'L';

    if(attribute & TABLE_CELL_CENTER) align = 'C';
    if(attribute & TABLE_CELL_RIGHT)  align = 'R';
    if(get_type() != TABLE_CELL_STRING && (attribute & TABLE_CELL_DECIMAL)) align = 'D';

    W_printf((char*) "%c%d%c", A2M_SEPCH, straddle, align);
}

void TableCell::print_start_attribute() const
{
    if(attribute & TABLE_CELL_BOLD)      W_printfReplEsc("~b");
    if(attribute & TABLE_CELL_ITALIC)    W_printfReplEsc("~i");
    if(attribute & TABLE_CELL_UNDERLINE) W_printfReplEsc("~u");
}

void TableCell::print_end_attribute() const
{
    if(attribute & TABLE_CELL_BOLD)      W_printfReplEsc("~B");
    if(attribute & TABLE_CELL_ITALIC)    W_printfReplEsc("~I");
    if(attribute & TABLE_CELL_UNDERLINE) W_printfReplEsc("~U");
}

bool TableCell::print_definition(int nb_columns, const bool title_line) const
{
    if(!check_print_def()) 
    {
        if(title_line)
            W_printf((char*) "%c1R", A2M_SEPCH);
        else
            W_printfRepl((char*) "&%dL ", nb_columns);
        return true;
    }

    int attribute = (int) get_attribute();
    // W_Print(...) functions expect OEM encoding
    std::string content_oem = get_content_oem();
    W_replace_line_break(content_oem);

    switch(get_type()) 
    {
        case TABLE_CELL_STRING :
        {
            start_print(nb_columns);
            print_start_attribute();
            if(title_line)
                W_printf((char*) "%s", (char*) content_oem.c_str());
            else
                W_printf((char*) "\"%s\"", (char*) content_oem.c_str());
            break;
        }
        case TABLE_CELL_LEC :
        {
            W_printfRepl((char*) "&%dL", nb_columns);
            print_start_attribute();
            W_printf((char*) "%s", (char*) content_oem.c_str());
            break;
        }
    }
    
    print_end_attribute();
    return true;
}

TableCell32 TableCell::convert_64_to_32bits()
{
    // NOTE: zero all bytes, so no uninitialized memory is written to binary files
    //       (the pointer field 'content' is read back by old 32-bit versions of IODE 
    //       (i.e. versions 6 and earlier))
    TableCell32 tc32;
    memset(&tc32, 0, sizeof(TableCell32));

    TableCellType type64 = this->get_type();
    if(type64 == TABLE_CELL_STRING)
    {
        // NOTE: always set content to 1, even if the string is empty.
        tc32.content = 1; 
        tc32.type = (char) type64;
        tc32.attribute = this->get_attribute();
    }
    else
    {
        tc32.content = this->is_null() ? 0 : 1;
        tc32.type = (char) type64;
        tc32.attribute = this->get_attribute();
    }
    memset(tc32.pad, '\0', 2);

    return tc32;
}

bool TableCell::convert_32_to_64bits(const TableCell32& cell32)
{
    if(cell32.type == TABLE_CELL_STRING)
        this->set_text("");
    // NOTE: if cell32.type == 0, assume it is a LEC cell with content = ""
    //       This can happen when reading binary formatted files
    else if(cell32.content != 0)
        this->set_lec("1");
    else
        this->set_lec("");

    return true;
}

/**
 *  Serializes a Table cell
 *  
 *  @param [in, out]    pointer to the pack before adding the cell
 *  @return             pointer to the new pack
 */
char* TableCell::to_binary(char *pack, int& p, int i, int j)
{
    int len;
    if(this->get_type() == TABLE_CELL_LEC)
    {
        std::string lec = this->get_content();
        if(lec.empty())
            return pack;

        char* pack_idt = NULL;
        Identity idt(lec);
        idt.to_binary(&pack_idt);
        len = P_len(pack_idt);
        pack = (char*) P_add(pack, pack_idt, len);
        p++;

        debug_packing("cell", "LEC  ", p, i, j, lec, len);
    }
    else
    {
        std::string text = this->get_content(false);
        char* c_text = (char*) text.c_str();
        len = (int) strlen(c_text) + 1;
        pack = (char*) P_add(pack, c_text, len);
        p++;

        debug_packing("cell", "STR  ", p, i, j, text, len);
    }

    return pack;
}

bool TableCell::from_binary(char *pack, int& p, int i, int j)
{
    char* packed_value = (char*) P_get_ptr(pack, p);

    if(this->get_type() == TABLE_CELL_STRING)
    {
        std::string content = (packed_value == NULL) ? "" : std::string(packed_value);
        debug_unpacking("cell", "STR  ", p, i, j, content);
        this->set_text(content);
    }
    else
    {   
        // NOTE: 'packed_value' is a serialized Identity
        char* c_lec = (char*) P_get_ptr(packed_value, 0);
        std::string lec = (c_lec == NULL) ? "" : std::string(c_lec);
        debug_unpacking("cell", "LEC  ", p, i, j, lec);
        this->set_lec(lec);
    }

    p++;
    return true;
}

// see the constructor Table(nb_columns) for the initialization of 
// the special 'div' line
void TableCell::sanitize_div(int j)
{
    // recompile the LEC expression
    if(this->get_type() == TABLE_CELL_STRING)
    {
        std::string lec = this->get_content();
        this->set_lec(lec);
    }

    if(j == 0 && this->is_null())
        this->set_lec("1");
}

std::size_t hash_value(const TableCell& cell)
{
    std::hash<TableCell> cell_hash;
    return cell_hash(cell);
}

// ========================= TableLine methods ========================= //

TableLine32 TableLine::convert_64_to_32bits()
{
    // NOTE: zero all bytes (the pointer field 'cells' and the bit-field 'unused' included).
    //       Old 32-bit versions of IODE (i.e. versions 6 and earlier) keep the value of 'cells' 
    //       read from binary files for lines other than CELL and TITLE lines and free it when 
    //       the table is deleted -> a non-zero value makes IODE 6 crash (access violation).
    TableLine32 tl32;
    memset(&tl32, 0, sizeof(TableLine32));

    tl32.type = (char) this->get_type();
    tl32.graph_type = (char) this->get_graph_type();
    tl32.right_axis = this->right_axis ? 1 : 0;
    tl32.pad[0] = '\0';

    return tl32;
}

bool TableLine::convert_32_to_64bits(const TableLine32& line32)
{
    this->set_graph_type((TableGraphType) line32.graph_type);
    this->right_axis = (bool) line32.right_axis;
    return true;
}

std::size_t hash_value(const TableLine& line)
{
    std::hash<TableLine> line_hash;
    return line_hash(line);
}


// ========================= Table methods ========================= //

static bool T_initialize_line(TableLine& line, const int nb_columns)
{
    bool success = true;
    switch(line.get_type()) 
    {
        case TABLE_LINE_CELL:
            line.set_graph_type(T_GRAPHDEFAULT);
            for(int i = 0; i < nb_columns; i++)
                line.cells.push_back(TableCell(TABLE_CELL_LEC, "", i));
            break;
        case TABLE_LINE_TITLE:
            line.cells.push_back(TableCell(TABLE_CELL_STRING));
            line.cells.back().set_align(TABLE_CELL_CENTER);
            line.cells.back().set_bold(true);   // default attribute for title line is bold
            break;
        case TABLE_LINE_SEP:
        case TABLE_LINE_FILES:
        case TABLE_LINE_MODE:
        case TABLE_LINE_DATE:
            break;
        default:
            kwarning(std::format("Table: could not initialize new line -> unknown line type {}", (int) line.get_type()));
            success = false;
    }

    return success;
}

static void T_initialize_divider(TableLine& divider_line, const int nb_columns)
{
    divider_line.cells.push_back(TableCell(TABLE_CELL_LEC, "1", 0));
    for(int j = 1; j < nb_columns; j++) 
        divider_line.cells.push_back(TableCell(TABLE_CELL_LEC, "1.0", j));
}

static void T_initialize_title(TableLine& title_line, const std::string& def, const bool utf8)
{
    std::string title;
    if(global_ws_cmt->contains(def))
        title = global_ws_cmt->get(def);
    else
        title = def;
    title = trim(title);

    if(utf8)
        title_line.cells[0].set_text_utf8(title);
    else
        title_line.cells[0].set_text(title);
}

static void T_initialize_col_names(TableLine& line, const int nb_columns)
{
    TableCell* cell = &(line.cells[0]);
    cell->set_lec("");
    for(int j = 1; j < nb_columns; j++) 
    {
        cell = &(line.cells[j]);
        cell->set_text("\"#S");
        cell->set_align(TABLE_CELL_CENTER);
    }
}

static std::vector<std::string> expand_lecs(const std::string& lecs)
{
    std::vector<std::string> v_lecs;
	if(!lecs.empty())
	{
		char* pattern = to_char_array(lecs);
		// Retrieves all variable names matching one or more patterns in global_ws_var (similar to grep)
		char* lst = K_expand(VARIABLES, NULL, pattern, '*');
		// Parses a string and replaces @filename and $listname by their contents
        v_lecs = lst ? expand_args(lst, 0, ";\t\n") : std::vector<std::string>();
		SCR_free(lst);
	}
    return v_lecs;
}

static std::vector<std::string> expand_lecs(const std::vector<std::string>& lecs)
{
    std::string lecs_str = join(lecs, ";");
    return expand_lecs(lecs_str);
}


Table::Table(const int nb_columns): nb_columns(nb_columns)
{        
    T_initialize_divider(this->divider_line, nb_columns);
}

Table::Table(const int nb_columns, const std::string& def, const std::vector<std::string>& lecs, 
	bool mode, bool files, bool date, const bool search_comment, const bool utf8)
    : nb_columns(nb_columns)
{
    T_initialize_divider(this->divider_line, nb_columns);

    append_line(TABLE_LINE_TITLE);
    T_initialize_title(this->lines.back(), def, utf8);
    append_line(TABLE_LINE_SEP);

    append_line(TABLE_LINE_CELL);
    T_initialize_col_names(this->lines.back(), nb_columns);
    append_line(TABLE_LINE_SEP);

    Comment comment;
    std::string lec;
    std::string line_title;
    std::vector<std::string> v_lecs = expand_lecs(lecs);
    for(const std::string& _lec_: v_lecs) 
    {
        append_line(TABLE_LINE_CELL);
        TableLine& line = lines.back();

        lec = utf8 ? utf8_to_oem(_lec_) : _lec_;

        // ---- line name (left column) ----

        // if lec represents a single variable, check in the 
        // Comments database for a comment with the same name
        if(search_comment && global_ws_cmt->contains(lec))
        {
            comment = global_ws_cmt->get_comment(lec);
            line_title = trim(comment);
        }
        else
            line_title = lec;

        line.cells[0].set_text(line_title);

        // ---- LEC expression (right column) ----
        for(int j = 1; j < nb_columns; j++)
            line.cells[j].set_lec(lec);
    }
    
    if(mode || files || date)
        append_line(TABLE_LINE_SEP);
    
    if(mode)  
        append_line(TABLE_LINE_MODE);
    
    if(files) 
        append_line(TABLE_LINE_FILES);
    
    if(date)  
        append_line(TABLE_LINE_DATE);
}

Table::Table(const int nb_columns, const std::string& def, const std::vector<std::string>& titles, 
	const std::vector<std::string>& lecs, bool mode, bool files, bool date, const bool search_comment, 
    const bool utf8) : nb_columns(nb_columns)
{
    T_initialize_divider(this->divider_line, nb_columns);

    append_line(TABLE_LINE_TITLE);
    T_initialize_title(this->lines.back(), def, utf8);
    append_line(TABLE_LINE_SEP);

    append_line(TABLE_LINE_CELL);
    T_initialize_col_names(this->lines.back(), nb_columns);
    append_line(TABLE_LINE_SEP);

    std::vector<std::string> v_lecs = expand_lecs(lecs);
    if(v_lecs.size() != titles.size())
    {
        std::string error_msg = "Table constructor: titles and lecs must have the same size ";
        error_msg += "after expansion of possible lists";
        throw std::invalid_argument(error_msg);
    }

    Comment comment;
    std::string lec;
    std::string title;
    std::string line_title;
    for(int i = 0; i < (int) titles.size(); i++)
    {
        title = titles[i];
        lec = v_lecs[i];
        if(utf8)
        {
            title = utf8_to_oem(title);
            lec = utf8_to_oem(lec);
        } 

        append_line(TABLE_LINE_CELL);
        TableLine& line = lines.back();

        // ---- line name (left column) ----

        // if title represents a single variable, check in the 
        // Comments database for a comment with the same name
        if(search_comment && global_ws_cmt->contains(title))
        {
            comment = global_ws_cmt->get_comment(title);
            line_title = trim(comment);
        }
        else
            line_title = title;

        line.cells[0].set_text(line_title);

        // ---- LEC expression (right column) ----
        if(utf8)
            lec = utf8_to_oem(lec);
        
        for(int j = 1; j < nb_columns; j++)
            line.cells[j].set_lec(lec);
    }
    
    if(mode || files || date)
        append_line(TABLE_LINE_SEP);
    
    if(mode)  
        append_line(TABLE_LINE_MODE);
    
    if(files) 
        append_line(TABLE_LINE_FILES);
    
    if(date)  
        append_line(TABLE_LINE_DATE);
}

Table::Table(const int nb_columns, const std::string& def, const std::string& lecs, 
	bool mode, bool files, bool date, const bool search_comment, const bool utf8) 
    : nb_columns(nb_columns)
{
    T_initialize_divider(this->divider_line, nb_columns);

    append_line(TABLE_LINE_TITLE);
    T_initialize_title(this->lines.back(), def, utf8);
    append_line(TABLE_LINE_SEP);

    append_line(TABLE_LINE_CELL);
    T_initialize_col_names(this->lines.back(), nb_columns);
    append_line(TABLE_LINE_SEP);

    std::string lec;
    std::string comment;
    std::string line_title;
    std::vector<std::string> v_lecs = expand_lecs(lecs);
    for(const std::string& _lec_: v_lecs) 
    {
        append_line(TABLE_LINE_CELL);
        TableLine& line = lines.back();

        lec = utf8 ? utf8_to_oem(_lec_) : _lec_;

        // ---- line name (left column) ----

        // if lec represents a single variable, check in the 
        // Comments database for a comment with the same name
        if(search_comment && global_ws_cmt->contains(lec))
        {
            comment = global_ws_cmt->get_comment(lec);
            line_title = trim(comment);
        }
        else
            line_title = lec;

        line.cells[0].set_text(line_title);

        // ---- LEC expression (right column) ----
        for(int j = 1; j < nb_columns; j++)
            line.cells[j].set_lec(lec);
    }
    
    if(mode || files || date)
        append_line(TABLE_LINE_SEP);
    
    if(mode)  
        append_line(TABLE_LINE_MODE);
    
    if(files) 
        append_line(TABLE_LINE_FILES);
    
    if(date)  
        append_line(TABLE_LINE_DATE);
}

Table::Table(const Table& table): nb_columns(table.nb_columns)
{
    this->set_language(table.get_language());
    this->set_gridx(table.get_gridx());
    this->set_gridy(table.get_gridy());
    this->set_graph_axis(table.get_graph_axis());
    this->set_text_alignment(table.get_text_alignment());
    repeat_columns = table.repeat_columns;
    
    divider_line.set_graph_type(table.divider_line.get_graph_type());
    divider_line.right_axis = table.divider_line.right_axis;
    divider_line.cells.clear();
    for(const TableCell& cell : table.divider_line.cells)
        divider_line.cells.push_back(cell);

    lines.clear();
    for(const TableLine& line : table.lines)
        lines.push_back(line);
    
    z_min = table.z_min;
    z_max = table.z_max;
    y_min = table.y_min;
    y_max = table.y_max;
    attribute = table.attribute;
    chart_box = table.chart_box;
    chart_shadow = table.chart_shadow;
}

Table::~Table()
{
    divider_line.cells.clear();
    
    if(lines.size() > 0)
    {
        for(int i = 0; i < lines.size(); i++)
            lines[i].cells.clear();
        lines.clear();
    }
}

// -------- LINES --------

TableLine* Table::append_line(const TableLineType line_type)
{
    TableLine line((TableLineType) line_type);
    bool success = T_initialize_line(line, nb_columns);
	if(!success) 
	    throw std::runtime_error("Cannot append a new line to the table");

    lines.push_back(line);
	return &this->lines.back();
}

TableLine* Table::insert_line(const int pos, const TableLineType line_type, const bool after)
{
    if(pos < 0 || pos >= this->lines.size())
    {
        std::string error_msg = "Table: failed to insert a line in the table at position " 
                                + std::to_string(pos) + ": position out of range [0," 
                                + std::to_string(lines.size() - 1) + "]";
        kerror(0, (char*) error_msg.c_str());
    }

    TableLine line((TableLineType) line_type);
    bool success = T_initialize_line(line, nb_columns);
    if(!success)
    {
        std::string error_msg = "Table: cannot insert a new line in the table at position " 
                                + std::to_string(pos);
        kerror(0, (char*) error_msg.c_str());
    }

    int insert_pos = after ? pos + 1 : pos;
    lines.insert(lines.begin() + insert_pos, line);

	return &this->lines[insert_pos];
}

// -------- REMOVE --------

void Table::remove_line(const int row)
{
    if(row < 0 || row >= lines.size())
        throw std::out_of_range("Table line index " + std::to_string(row) + " is out of range [0, " + 
            std::to_string(lines.size()) + ").");
    lines.erase(lines.begin() + row);
}

// -------- OTHER METHODS --------

bool Table::print_definition() const
{
    W_printf((char*) "\n.tl\n");

    /* lines */
    for(const TableLine& line : lines) 
    {
        switch(line.get_type()) 
        {
            case TABLE_LINE_CELL :
                for(const TableCell& cell: line.cells)
                    cell.print_definition(1);
                W_printf((char*) "\n");
                break;

            case TABLE_LINE_TITLE :
                line.cells[0].print_definition(nb_columns);
                W_printf((char*) "\n");
                break;

            case TABLE_LINE_SEP   :
            case TABLE_ASCII_BOLD_LINE  :
                W_printf((char*) ".tl\n");
                break;
            case TABLE_LINE_MODE  :
                W_printfRepl((char*) "&%dL[MODE]\n", nb_columns);
                break;
            case TABLE_LINE_DATE  :
                W_printfRepl((char*) "&%dL[DATE]\n", nb_columns);
                break;
            case TABLE_LINE_FILES :
                W_printfRepl((char*) "&%dL[FILES]\n", nb_columns);
                break;

            default       :
                break;
        }
    }

    /* div */
    bool print_divider = false;
    for(const TableCell& cell: divider_line.cells)
        if(cell.check_print_def())
        {
            print_divider = true;
            break;
        }
    
    if(print_divider) 
    {
        W_printfRepl((char*) ".tl\n&%dC%cbColumn divisors%cB\n.tl\n", nb_columns, A2M_ESCCH, A2M_ESCCH); /* JMP 14-06-96 */
        for(const TableCell& cell: divider_line.cells)
            cell.print_definition(1);
    }

    W_printf((char*) "\n.tl\n");
    return true;
}

Table32 Table::convert_64_to_32bits()
{
    // NOTE: zero all bytes, so no uninitialized memory is written to binary files
    //       (the pointer field 'lines' included)
    Table32 tbl32;
    memset(&tbl32, 0, sizeof(Table32));

    tbl32.language = (short) this->get_language();
    tbl32.repeat_columns = this->repeat_columns;
    tbl32.nb_columns = this->nb_columns;
    tbl32.nb_lines = (int) this->lines.size();

    tbl32.divider_line = this->divider_line.convert_64_to_32bits();

    tbl32.z_min = this->z_min;
    tbl32.z_max = this->z_max;
    tbl32.y_min = this->y_min;
    tbl32.y_max = this->y_max;
    tbl32.attribute = this->attribute;
    tbl32.chart_box = this->chart_box;
    tbl32.chart_shadow = this->chart_shadow;
    tbl32.chart_gridx = (char) this->get_gridx();
    tbl32.chart_gridy = (char) this->get_gridy();
    tbl32.chart_axis_type = (char) this->get_graph_axis();
    tbl32.text_alignment = (char) this->get_text_alignment();
    memset(tbl32.pad, '\0', sizeof(tbl32.pad));

    return tbl32;
}

bool Table::convert_32_to_64bits(const Table32& table32)
{
    this->set_language((TableLang) table32.language);
    this->repeat_columns = table32.repeat_columns;
    this->nb_columns = table32.nb_columns;

    this->divider_line.convert_32_to_64bits(table32.divider_line);

    this->z_min = table32.z_min;
    this->z_max = table32.z_max;
    this->y_min = table32.y_min;
    this->y_max = table32.y_max;
    this->attribute = table32.attribute;
    this->chart_box = table32.chart_box;
    this->chart_shadow = table32.chart_shadow;
    this->set_gridx((TableGraphGrid) table32.chart_gridx);
    this->set_gridy((TableGraphGrid) table32.chart_gridy);
    this->set_graph_axis((TableGraphAxis) table32.chart_axis_type);
    this->set_text_alignment((TableTextAlign) table32.text_alignment);

    return true;
}

std::shared_ptr<Table> binary_to_tbl(char* pack)
{
    int p = 0;

    /* table header */
    Table32* tbl32 = (Table32*) P_get_ptr(pack, 0);
    std::shared_ptr<Table> tbl_ptr = std::make_shared<Table>(tbl32->nb_columns);
    tbl_ptr->convert_32_to_64bits(*tbl32);
    debug_unpacking("Table    ", "", 0);

    /* divider line */
    TableCell32* cells32 = (TableCell32*) P_get_ptr(pack, 1);
    debug_unpacking("line", "DIV  ", 1);

    // NOTE: new Table(tbl32->nb_columns) above creates a table with a 'divider' line 
    //       with nb_columns cells of type TABLE_CELL_LEC and content = ""
    p = 2;
    int k = 0;
    for(TableCell& cell : tbl_ptr->divider_line.cells) 
    {
        TableCell32* cell32 = cells32 + k;
        cell.convert_32_to_64bits(*cell32);
        debug_unpacking("cell", "DIV  ", p, 0, k, (cell32->content == 0) ? " NO" : " YES");
        if(cell32->content != 0)
            cell.from_binary(pack, p, 0, k);
        cell.set_attribute(cell32->attribute);
        cell.sanitize_div(k);
        k++;
    }
    
    /* lines */
    TableLine32* lines32 = (TableLine32*) P_get_ptr(pack, p);
    debug_unpacking("LINES    ", "", p);
    p++;

    TableCell* cell = nullptr;
    TableLine32* line32 = nullptr;
    TableCell32* cell32 = nullptr;
    for(int i = 0; i < tbl32->nb_lines; i++) 
    {
        line32 = lines32 + i;
        switch(line32->type) 
        {
            case TABLE_LINE_CELL:
            {
                TableLine line(TableLineType::TABLE_LINE_CELL);
                line.convert_32_to_64bits(*line32);

                cells32 = (TableCell32*) P_get_ptr(pack, p);
                debug_unpacking("line", "CELL ", p, i);
                p++;

                for(int j = 0; j < tbl_ptr->nb_columns; j++) 
                {
                    cell32 = cells32 + j;
                    // if cell type not properly set, assume it is a LEC cell
                    // -> may happen when reading binary formatted files <-
                    if(!(cell32->type == TABLE_CELL_STRING || cell32->type == TABLE_CELL_LEC))
                        cell32->type = TABLE_CELL_LEC;
                    if(cell32->type == TABLE_CELL_STRING)
                        cell = new TableCell(TABLE_CELL_STRING);
                    else
                        cell = new TableCell(TABLE_CELL_LEC, "", j);
                    cell->convert_32_to_64bits(*cell32);
                    if(cell32->content != 0) 
                        cell->from_binary(pack, p, i, j);
                    cell->set_attribute(cell32->attribute);
                    line.cells.push_back(*cell);
                }

                tbl_ptr->lines.push_back(line);
                break;
            }
            case TABLE_LINE_TITLE:
            {
                TableLine line(TableLineType::TABLE_LINE_TITLE);
                line.convert_32_to_64bits(*line32);

                cell32 = (TableCell32*) P_get_ptr(pack, p);
                debug_unpacking("line", "TITLE", p, i);
                p++;

                cell = new TableCell(TABLE_CELL_STRING);
                cell->convert_32_to_64bits(*cell32);
                if(cell32->content != 0) 
                    cell->from_binary(pack, p, i, 0);
                cell->set_attribute(cell32->attribute);
                line.cells.push_back(*cell);

                tbl_ptr->lines.push_back(line);
                break;
            }
            case TABLE_LINE_SEP:
            {
                TableLine line(TableLineType::TABLE_LINE_SEP);
                debug_unpacking("line", "SEP  ", p, i);
                tbl_ptr->lines.push_back(line);
                break;
            }
            case TABLE_LINE_MODE:
            {
                TableLine line(TableLineType::TABLE_LINE_MODE);
                debug_unpacking("line", "MODE ", p, i);
                tbl_ptr->lines.push_back(line);
                break;
            }
            case TABLE_LINE_FILES:
            {
                TableLine line(TableLineType::TABLE_LINE_FILES);
                debug_unpacking("line", "FILES", p, i);
                tbl_ptr->lines.push_back(line);
                break;
            }
            case TABLE_LINE_DATE:
            {
                TableLine line(TableLineType::TABLE_LINE_DATE);
                debug_unpacking("line", "DATE ", p, i);
                tbl_ptr->lines.push_back(line);
                break;
            }
            default:
                std::string msg = "Unpacking table line: invalid line type " + std::to_string(line32->type); 
                msg += " at line " + std::to_string(i);
                kwarning(msg.c_str());
                break;
        }
    }

    return tbl_ptr;
}

std::size_t hash_value(const Table& table)
{
    std::hash<Table> tbl_hash;
    return tbl_hash(table);
}

// ========================= KDBTables methods ========================= //

std::string KDBTables::get_title(const std::string& name) const
{
	// throw exception if table with passed position is not valid
	if(!this->contains(name))
		throw std::runtime_error("Cannot get title of table with name '" + name + "'.\n" +
			                     "The table with name '" + name + "' does not exist in the database.");
    std::shared_ptr<Table> tbl_ptr = this->get_obj_ptr(name);
    std::string title = tbl_ptr->get_title();
    return title;
}

bool KDBTables::add(const std::string& name, const int nbColumns)
{
	Table table(nbColumns);
	return KDBTemplate::add(name, table);
}

bool KDBTables::add(const std::string& name, const int nbColumns, const std::string& def, 
	const std::vector<std::string>& vars, bool mode, bool files, bool date, 
    const bool search_comment, const bool utf8)
{
	Table table(nbColumns, def, vars, mode, files, date, search_comment, utf8);
	return KDBTemplate::add(name, table);
}

bool KDBTables::add(const std::string& name, const int nbColumns, const std::string& def, 
	const std::vector<std::string>& titles, const std::vector<std::string>& lecs, 
	bool mode, bool files, bool date, const bool search_comment, const bool utf8)
{
	Table table(nbColumns, def, titles, lecs, mode, files, date, search_comment, utf8);
	return KDBTemplate::add(name, table);
}

bool KDBTables::add(const std::string& name, const int nbColumns, const std::string& def, 
	const std::string& lecs, bool mode, bool files, bool date, const bool search_comment, 
    const bool utf8)
{
	Table table(nbColumns, def, lecs, mode, files, date, search_comment, utf8);
	return KDBTemplate::add(name, table);
}

void KDBTables::print_to_file(const std::string& destination_file, const std::string& gsample, 
	const std::string& names, const int nb_decimals, const char format)
{
	ComputedTable::initialize_printing(destination_file, format);

	std::shared_ptr<Table> tbl_ptr;
	ComputedTable* computed_table;
	std::set<std::string> v_names = filter_names(names);
	for(const std::string& name : v_names)
	{
		tbl_ptr = this->get_obj_ptr(name);
		computed_table = new ComputedTable(tbl_ptr.get(), gsample, nb_decimals);
		computed_table->print_to_file();
		delete computed_table;
	}

	ComputedTable::finalize_printing();
}

bool KDBTables::binary_to_obj(const std::string& name, char* pack)
{
    debug_unpacking("table " + name, "--------------------------------", -1);
    std::shared_ptr<Table> tbl_ptr = binary_to_tbl(pack);
    if(!tbl_ptr)
        return false;
    this->add_obj_ptr(name, tbl_ptr);
    return true;
}

/**
 * Serializes a Table object. 
 *
 * @param [out] pack    (char **)   placeholder for the pointer to the packed Table
 * @param [in]  name    string      table name
 * @return                          true if the serialization succeeded, false otherwise 
*/
bool KDBTables::obj_to_binary(char** pack, const std::string& name)
{
    debug_packing("table " + std::string(name), "--------------------------------", -1);
    
    *pack = NULL;
    std::shared_ptr<Table> tbl_ptr = this->get_obj_ptr(name);
    if(!tbl_ptr)
        return false;

    int p = -1;
    *pack = (char*) P_create();

    /* table header */

    Table32 tbl32 = tbl_ptr->convert_64_to_32bits();
    *pack = (char*) P_add(*pack, (char*) &tbl32, sizeof(Table32));
    p++;
    debug_packing("Table      ", "", p);

    /* divider line */

    // a) serialize cells except their content
    std::vector<TableCell32> cells32; 
    cells32.reserve(tbl_ptr->nb_columns);
    for(TableCell& cell : tbl_ptr->divider_line.cells)
    {
        TableCell32 cell32 = cell.convert_64_to_32bits();
        cells32.push_back(cell32);
    }
    int nb_cells = (int) cells32.size();
    *pack = (char*) P_add(*pack, (char*) cells32.data(), sizeof(TableCell32) * nb_cells);
    p++;

    debug_packing("line", "DIV  ", p);

    int k = 0;
    for(TableCell32& cell32 : cells32)
    {
        debug_packing("cell", "DIV  ", p+k+1, 0, k, (cell32.content == 1) ? "YES" : "NO");
        k++;
    }

    cells32.clear();

    // b) serialize cells content
    k = 0;
    for(TableCell& cell : tbl_ptr->divider_line.cells)
    {
        *pack = cell.to_binary(*pack,  p, 0, k);
        k++;
    }

    /* lines */

    // a) serialize lines except their cells
    std::vector<TableLine32> lines32;
    int nb_lines = (int) tbl_ptr->lines.size();
    lines32.reserve(nb_lines);
    for(TableLine& line : tbl_ptr->lines)
    {
        TableLine32 line32 = line.convert_64_to_32bits();
        lines32.push_back(line32);
    }
    *pack = (char*) P_add(*pack, (char*) lines32.data(), sizeof(TableLine32) * nb_lines);
    p++;

    debug_packing("LINES    ", "", p);

    lines32.clear();

    // b) serialize cells of lines
    int i = 0;
    for(TableLine& line: tbl_ptr->lines) 
    {
        switch(line.get_type()) 
        {
            case TABLE_LINE_CELL:
            {
                // a) serialize cells except their content
                cells32.reserve(tbl_ptr->nb_columns);
                for(TableCell& cell : line.cells) 
                {
                    TableCell32 cell32 = cell.convert_64_to_32bits();
                    cells32.push_back(cell32);
                }
                *pack = (char*) P_add(*pack, (char*) cells32.data(), sizeof(TableCell32) * tbl_ptr->nb_columns);
                p++;

                debug_packing("line", "CELL ", p, i);

                int j = 0;
                for(TableCell32& cell32 : cells32)
                {
                    debug_packing("content? ", "", p+j+1, i, j, (cell32.content == 1) ? "YES" : "NO");
                    j++;
                }
                
                cells32.clear();

                // b) serialize cells content
                j = 0;
                for(TableCell& cell : line.cells)
                {
                    *pack = cell.to_binary(*pack, p, i, j);
                    j++;
                } 
                break;
            }
            case TABLE_LINE_TITLE:
            {
                TableCell cell = line.cells[0];
                // a) serialize cell except its content
                TableCell32 cell32 = cell.convert_64_to_32bits();
                *pack = (char*) P_add(*pack, (char*) &cell32, sizeof(TableCell32));
                p++;

                debug_packing("line", "TITLE", p, i);
                debug_packing("content? ", "", p+1, i, 0, (cell32.content == 1) ? "YES" : "NO");

                // b) serialize cell content
                *pack = cell.to_binary(*pack, p, i, 0);
                break;
            }
            case TABLE_LINE_SEP:
                debug_packing("line", "SEP  ", p, i);
                break;
            case TABLE_ASCII_LINE_MODE:
                debug_packing("line", "MODE ", p, i);
                break;
            case TABLE_LINE_FILES:
                debug_packing("line", "FILES", p, i);
                break;
            case TABLE_LINE_DATE:
                debug_packing("line", "DATE ", p, i);
                break;
            default:
                std::string msg = "Packing table line: invalid line type " + std::to_string(line.get_type()); 
                msg += " at line " + std::to_string(i);
                kwarning(msg.c_str());
                break;
        }
        i++;
    }

    return true;
}

bool KDBTables::grep_obj(const std::string& name, const std::string& pattern, 
    const bool ecase, const bool forms, const bool texts, const char all) const
{
    bool found = false;
    std::string text;

    std::shared_ptr<Table> tbl_ptr = this->get_obj_ptr(name);
    for(const TableLine& tline : tbl_ptr->lines) 
    {
        if(found) 
            break;
        
        switch(tline.get_type()) 
        {
            case TABLE_LINE_SEP   :
            case TABLE_LINE_MODE  :
            case TABLE_LINE_DATE  :
            case TABLE_LINE_FILES :
                break;
            case TABLE_LINE_TITLE :
            {
                TableCell cell = tline.cells[0];
                if(texts)
                {
                    text = cell.get_content(true);
                    found = wrap_grep_gnl(pattern, text, ecase, all);
                } 
                break;
            }
            case TABLE_LINE_CELL :
            {
                found = false;
                for(const TableCell& cell : tline.cells)
                {
                    if(found) 
                        break;
                    
                    if((texts && cell.get_type() == TABLE_CELL_STRING) || 
                       (forms && cell.get_type() == TABLE_CELL_LEC))
                       {
                            text = cell.get_content(true);
                            found = wrap_grep_gnl(pattern, text, ecase, all);
                       }
                }
                break;
            }
        }
    }
    
    return found;
}

/**
 *  Computes a table on a GSample and returns a string containing the result
 *  (one line per non empty table line, cells separated by '\t', lines separated by '\n').
 *
 *  @param [in]  const std::string&  name     table name
 *  @param [in]  const std::string&  gsample  GSample (empty: the whole sample of the Variables workspace)
 *  @param [out] int*                nc       number of columns of the result
 *  @param [out] int*                nl       number of lines of the result
 *  @param [in]  int                 nbdec    number of decimals
 *  @return      std::string                  computed table, "" if no sample is defined,
 *                                            "Error in Tbl or Smpl" if the table or the GSample is invalid
 */
std::string KDBTables::dde_create_table(const std::string& name, const std::string& gsample,
    int *nc, int *nl, int nbdec)
{
    int nf = 0, nm = 0;
    std::vector<COL> columns;

    std::shared_ptr<Table> tbl_ptr = global_ws_tbl->get_obj_ptr(name);
    std::shared_ptr<Sample> smpl = global_ws_var->get_sample();

    if(!smpl || smpl->nb_periods == 0)
        return "";

    // default GSample: the whole sample of the Variables workspace
    std::string gsmpl = gsample;
    if(gsmpl.empty())
        gsmpl = smpl->start_period.to_string() + ":" + std::to_string(smpl->nb_periods);

    int dim = initialize_columns(tbl_ptr, gsmpl, columns);
    if(dim < 0)
        return "Error in Tbl or Smpl";

    v_tbl_filenames = extract_files_tbl(columns);
    if(v_tbl_filenames.empty())
        return "Error in Tbl or Smpl";
    tbl_find_mode(columns, tbl_mode, 2);

    *nc = dim + 1;
    *nl = 1;

    std::vector<std::string> lines;
    for(TableLine& line : tbl_ptr->lines)
    {
        std::string buf;
        switch(line.get_type())
        {
            case TABLE_LINE_SEP   :
                break;
            case TABLE_LINE_DATE  :
                buf += long_to_date(current_date_to_long(), "dd/mm/yy");
                break;
            case TABLE_LINE_MODE  :
                for(int j = 0; j < MAX_MODE; j++)
                {
                    if(tbl_mode[j] == 0)
                        continue;
                    buf += "(" + std::string(COL_OPERS[j + 1]) + ") ";
                    buf += KLG_OPERS_TEXTS[j + 1][K_LANG];
                    buf += "\n";
                    nm++;
                }
                break;
            case TABLE_LINE_FILES :
                for(const std::string& filename : v_tbl_filenames)
                {
                    buf += filename + "\n";
                    nf++;
                }
                break;
            case TABLE_LINE_TITLE :
                buf += IodeTblCell(&(line.cells[0]), NULL, nbdec);
                break;
            case TABLE_LINE_CELL  :
                clear_tbl_columns(columns);
                if(execute_tbl_columns(*tbl_ptr, line, columns) < 0)
                    buf += "Error in calc";
                else
                {
                    for(int j = 0; j < (int) columns.size(); j++)
                    {
                        int d = j % tbl_ptr->nb_columns;
                        if(tbl_ptr->repeat_columns == 0 && d == 0 && j != 0)
                            continue;
                        buf += IodeTblCell(&(line.cells[d]), &columns[j], nbdec);
                        buf += "\t";
                    }
                }
                break;
        }

        if(!buf.empty())
        {
            lines.push_back(buf);
            (*nl)++;
        }
    }

    *nl += nf + nm;
    v_tbl_filenames.clear();
    return join(lines, "\n");
}

char* KDBTables::dde_create_obj_by_name(const std::string& name, int* nc, int* nl)
{
    return  NULL;
}

/**
 *  Print the table in position pos in kdb.  
 *  
 *  If B_TABLE_TITLE != 0, print the table title.
 *  If B_TABLE_TITLE == 1, print the table name and its title.
 *  If B_TABLE_TITLE == 0, print the table definition.
 *  
 *  @param [in] kdb KDB*        KDB of tables
 *  @param [in] pos int         position of the table in kdb
 *  @return         int         -1 if the table cannot be found in kdb
 */
bool KDBTables::print_obj_def(const std::string& name)
{
    std::shared_ptr<Table> tbl_ptr = this->get_obj_ptr(name);
    if(!tbl_ptr) 
        return false;
    
    // W_Print(...) functions expect OEM encoding
    std::string title_oem = tbl_ptr->get_title_oem();
    if(B_TABLE_TITLE) 
    {
        if(B_TABLE_TITLE == 1) 
            W_printfReplEsc((char*) "\n~b%s~B : %s\n", name.c_str(), title_oem.c_str());
        else 
            W_printf((char*) "\n%s\n", title_oem.c_str());
        return true;
    }

    B_PrintRtfTopic((char*) title_oem.c_str());
    W_printf((char*) ".tb %d\n", tbl_ptr->nb_columns);
    W_printfRepl((char*) ".sep &\n");
    W_printfRepl((char*) "&%dC%cb%s : definition%cB\n", tbl_ptr->nb_columns, 
                 A2M_ESCCH, name.c_str(), A2M_ESCCH);
    bool success = tbl_ptr->print_definition();
    W_printf((char*) ".te\n");
    return success;
}

void KDBTables::update_reference_db()
{
    global_ref_tbl[0] = this->shared_from_this();
}

bool KDBTables::scan(const std::string& list_var, const std::string& list_scal)
{
    if(this->size() == 0) 
        return true;

    KDBVariablesPtr exo_ptr = KDBVariables::Create(false);
    KDBScalarsPtr scal_ptr = KDBScalars::Create(false);

    for(const auto& [_, tbl_ptr] : this->k_objs)
    {
        std::shared_ptr<CLEC> clec = nullptr;
        KDBTablesPtr kdb_empty_ptr = KDBTables::Create(false);
        for(int k = 0; k < tbl_ptr->lines.size(); k++)   
        {
            if(tbl_ptr->lines[k].get_type() != TABLE_LINE_CELL) 
                continue;
            
            for(TableCell& cell: tbl_ptr->lines[k].cells) 
            {
                if(cell.get_type() != TABLE_CELL_LEC) 
                    continue;
    
                clec = cell.get_compiled_lec();
                clec_scan(*kdb_empty_ptr, clec, exo_ptr, scal_ptr);
            }
        }
    }

    std::vector<std::string> lst;
    try
    {
        lst = scal_ptr->grep("*", true, true, false, false, '*');
        global_ws_lst->set_list(list_scal, lst, 200);

        lst = exo_ptr->grep("*", true, true, false, false, '*');
        global_ws_lst->set_list(list_var, lst, 200);
    }
    catch(const std::exception& e)
    {
        kwarning(e.what());
        return false;
    }

    return true;
}
