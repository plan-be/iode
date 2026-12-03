#include "pch.h"


class TablesTest : public TestAbstract, public ::testing::Test
{
protected:
    std::shared_ptr<Table> tbl_ptr;

    void SetUp() override
    {
        global_ws_tbl->load(str_input_test_dir + "fun.at");
        tbl_ptr = global_ws_tbl->get_and_check_obj_ptr("GFRPC");
    }

    void TearDown() override 
    {
        global_ws_tbl->clear();
        tbl_ptr.reset();
    }
};


// Test that a Table* 'tbl' object added to global_ws_tbl using add() and a Table* 'extracted_tbl' object 
// extracted using get_and_check_obj_ptr() are exactly the same
TEST_F(TablesTest, AddGetTable)
{
    global_ws_cmt->load(str_input_test_dir + "fun.ac");
    global_ws_var->load(str_input_test_dir + "fun.av");

    // --- create a C struct Table
    bool utf8 = true;
    int nb_columns = 2;
    std::string title = "A title with specïal çharàcters";
    std::vector<std::string> v_vars = { "GOSG", "YDTG", "DTH", "DTF", "IT", "YSSG+COTRES", "RIDG", "OCUG"};
    bool mode = true;
    bool files = true;
    bool date = true;
    bool search_comment = true;

    Table* tbl = new Table(nb_columns, title, v_vars, mode, files, date, search_comment, utf8);

    // test if the Table object has been correctly initialized
    TableCell* cell;
    TableLine* line;
    // --- divider line ---
    cell = &(tbl->divider_line.cells[0]);
    ASSERT_EQ(cell->get_type(), TABLE_CELL_LEC);
    ASSERT_EQ(cell->get_content(), "1");
    cell = &(tbl->divider_line.cells[1]);
    ASSERT_EQ(cell->get_type(), TABLE_CELL_LEC);
    ASSERT_EQ(cell->get_content(), "1.0");
    // --- title line ---
    int i = 0;
    line = &tbl->lines[i++];
    ASSERT_EQ(line->get_type(), TABLE_LINE_TITLE);
    cell = &(line->cells[0]);
    ASSERT_EQ(cell->get_content_utf8(), title);
    // --- separator line ---
    line = &tbl->lines[i++];
    ASSERT_EQ(line->get_type(), TABLE_LINE_SEP);
    // --- first line ---
    line = &tbl->lines[i++];
    ASSERT_EQ(line->get_type(), TABLE_LINE_CELL);
    cell = &(line->cells[0]);
    ASSERT_EQ(cell->get_type(), TABLE_CELL_LEC);
    cell = &(line->cells[1]);
    ASSERT_EQ(cell->get_type(), TABLE_CELL_STRING);
    ASSERT_EQ(cell->get_content(), "#S");
    // --- separator line ---
    line = &tbl->lines[i++];
    ASSERT_EQ(line->get_type(), TABLE_LINE_SEP);
    // --- variables lines ---
    std::string comment;
    std::string variable;
    for(int v = 0; v < v_vars.size(); v++)
    {
        // std::cout << "testing line " << i << ", var = " << vars[v] << std::endl;
        line = &tbl->lines[i++];
        variable = v_vars[v];
        ASSERT_EQ(line->get_type(), TABLE_LINE_CELL);
        for(int j = 0; j < nb_columns; j++)
        {
            cell = &line->cells[j];
            if(j == 0)
            {
                ASSERT_EQ(cell->get_type(), TABLE_CELL_STRING);
                /*
                if(global_ws_cmt->contains(variable))
                    ASSERT_EQ(cell->get_content_utf8(), global_ws_cmt->get_comment_utf8(variable));
                else
                    ASSERT_EQ(cell->get_content(), variable);
                */

                // title with special characters
                if(variable == "YDTG")
                    ASSERT_EQ(cell->get_content_utf8(), "Overheid: geïnde indirecte belastingen.");
            }
            else
            {
                ASSERT_EQ(cell->get_type(), TABLE_CELL_LEC);
                ASSERT_EQ(cell->get_content(), variable);
            }
        }
    }
    // --- separator line ---
    line = &tbl->lines[i++];
    ASSERT_EQ(line->get_type(), TABLE_LINE_SEP);
    // --- mode/files/date lines ---
    ASSERT_EQ(tbl->lines[i++].get_type(), TABLE_LINE_MODE);
    ASSERT_EQ(tbl->lines[i++].get_type(), TABLE_LINE_FILES);
    ASSERT_EQ(tbl->lines[i++].get_type(), TABLE_LINE_DATE);

    // --- add the table to the Tables KDB
    std::string name = "TABLE";
    global_ws_tbl->add(name, *tbl);

    // --- extract the table from the Table KDB
    std::shared_ptr<Table> extracted_tbl = global_ws_tbl->get_and_check_obj_ptr(name);

    // --- check that both table are exactly the same
    // ----- check all attributes that are not of type TableLine 
    ASSERT_EQ(tbl->get_language(), extracted_tbl->get_language());
    ASSERT_EQ(tbl->repeat_columns, extracted_tbl->repeat_columns);
    ASSERT_EQ(tbl->nb_columns, extracted_tbl->nb_columns);
    ASSERT_EQ(tbl->lines.size(), extracted_tbl->lines.size());
    ASSERT_EQ(tbl->z_min, extracted_tbl->z_min);
    ASSERT_EQ(tbl->z_max, extracted_tbl->z_max);
    ASSERT_EQ(tbl->y_min, extracted_tbl->y_min);
    ASSERT_EQ(tbl->y_max, extracted_tbl->y_max);
    ASSERT_EQ(tbl->attribute, extracted_tbl->attribute);
    ASSERT_EQ(tbl->chart_box, extracted_tbl->chart_box);
    ASSERT_EQ(tbl->chart_shadow, extracted_tbl->chart_shadow);
    ASSERT_EQ(tbl->get_gridx(), extracted_tbl->get_gridx());
    ASSERT_EQ(tbl->get_gridy(), extracted_tbl->get_gridy());
    ASSERT_EQ(tbl->get_graph_axis(), extracted_tbl->get_graph_axis());
    ASSERT_EQ(tbl->get_text_alignment(), extracted_tbl->get_text_alignment());

    TableCell* cell_original;
    TableCell* cell_extracted;

    // ----- check div line 
    ASSERT_EQ(tbl->divider_line.get_type(), extracted_tbl->divider_line.get_type());
    ASSERT_EQ(tbl->divider_line.get_graph_type(), extracted_tbl->divider_line.get_graph_type());
    ASSERT_EQ(tbl->divider_line.right_axis, extracted_tbl->divider_line.right_axis);
    for(int j = 0; j < tbl->nb_columns; j++)
    {
        cell_original = &(tbl->divider_line.cells[j]);
        cell_extracted = &(extracted_tbl->divider_line.cells[j]);
        ASSERT_EQ(cell_original->get_type(), TABLE_CELL_LEC);
        ASSERT_EQ(cell_extracted->get_type(), TABLE_CELL_LEC);
        ASSERT_EQ(cell_original->get_attribute(), cell_extracted->get_attribute());
        if(j == 0)
            ASSERT_EQ(cell_original->get_attribute(), TABLE_CELL_LEFT);
        else
            ASSERT_EQ(cell_original->get_attribute(), TABLE_CELL_DECIMAL);
        ASSERT_EQ(cell_original->get_content(), cell_extracted->get_content());
    }

    // ----- check all lines 
    TableLine* line_original;
    TableLine* line_extracted;
    for(int i = 0; i < tbl->lines.size(); i++)
    {
        line_original = &tbl->lines[i];
        line_extracted = &extracted_tbl->lines[i];

        ASSERT_EQ(line_original->get_type(), line_extracted->get_type());
        ASSERT_EQ(line_original->get_graph_type(), line_extracted->get_graph_type());
        ASSERT_EQ(line_original->right_axis, line_extracted->right_axis);

        switch (line_original->get_type())
        {
        case TableLineType::TABLE_LINE_TITLE:
            cell_original = &line_original->cells[0];
            cell_extracted = &line_extracted->cells[0];
            ASSERT_EQ(cell_original->get_content(), cell_extracted->get_content());
            break;
        case TableLineType::TABLE_LINE_CELL:
            for(int j = 0; j < tbl->nb_columns; j++)
            {
                cell_original = &line_original->cells[j];
                cell_extracted = &line_extracted->cells[j];
                ASSERT_EQ(cell_original->get_type(), cell_extracted->get_type());
                ASSERT_EQ(cell_original->get_attribute(), cell_extracted->get_attribute());
                ASSERT_EQ(cell_original->get_content(), cell_extracted->get_content());
            }
            break;
        default:
            ASSERT_EQ(line_original->cells.size(), 0);
            ASSERT_EQ(line_extracted->cells.size(), 0);
            break;
        }
    }

    std::hash<Table> tbl_hasher;
    std::size_t hash_tbl = tbl_hasher(*tbl);
    std::size_t hash_extracted_tbl = tbl_hasher(*extracted_tbl);
    ASSERT_EQ(hash_tbl, hash_extracted_tbl);

    global_ws_tbl->remove(name);
}

TEST_F(TablesTest, ConstructorSearchComment)
{
    std::string title;
    bool search_comment;
    std::string line_title;
    bool utf8 = true;

    global_ws_cmt->load(str_input_test_dir + "fun.ac");
    global_ws_var->load(str_input_test_dir + "fun.av");

    int nb_columns = 2;
    std::vector<std::string> v_lecs = {"GOSG", "YSSG+COTRES", "RIDG"};
    bool mode = true;
    bool files = true;
    bool date = true;

    // test with search_comment = true (default value)
    search_comment = true;
    title = "search for comment ? YES";
    Table tbl(nb_columns, title, v_lecs, mode, files, date, search_comment, utf8);

    for(int i = 0; i < v_lecs.size(); i++)
    {
        std::string lec = v_lecs[i];
        TableLine& line = tbl.lines[i + 4]; // +4 to skip title and separator lines
        EXPECT_EQ(line.get_type(), TABLE_LINE_CELL);
        line_title = line.cells[0].get_content();
        if(global_ws_cmt->contains(lec))
            ASSERT_EQ(line_title, global_ws_cmt->get(lec));
        else
            ASSERT_EQ(line_title, lec);
    }

    // test with search_comment = false 
    // (IODE commands $PrintVar and $ViewVar -> B_ViewPrintVar())
    search_comment = false;
    title = "search for comment ? NO";
    Table tbl_as_it(nb_columns, title, v_lecs, mode, files, date, search_comment, utf8);

    for(int i = 0; i < v_lecs.size(); i++)
    {
        std::string lec = v_lecs[i];
        TableLine& line = tbl_as_it.lines[i + 4]; // +4 to skip title and separator lines
        EXPECT_EQ(line.get_type(), TABLE_LINE_CELL);
        line_title = line.cells[0].get_content();
        ASSERT_EQ(line_title, lec);
    }
}

TEST_F(TablesTest, CopyConstructor)
{
    int nb_columns = tbl_ptr->nb_columns;
    global_ws_var->load(str_input_test_dir + "fun.var");

    Table copied_table(*tbl_ptr);
    ASSERT_EQ(*tbl_ptr, copied_table);

    TableLine& line0 = tbl_ptr->lines[0];
    TableLine copied_line0(line0);
    ASSERT_EQ(line0, copied_line0);

    TableLine& line5 = tbl_ptr->lines[5];
    TableLine copied_line5(line5);
    ASSERT_EQ(line5, copied_line5);

    TableCell& cell0 = line5.cells[0];
    TableCell copied_cell0(cell0);
    ASSERT_EQ(cell0, copied_cell0);
 
    TableCell& cell1 = line5.cells[1];
    TableCell copied_cell1(cell1);
    ASSERT_EQ(cell1, copied_cell1);
}

TEST_F(TablesTest, Dimension)
{
    EXPECT_EQ(tbl_ptr->lines.size(), 31);
    EXPECT_EQ(tbl_ptr->nb_columns, 2);
}

TEST_F(TablesTest, NotLineMethods)
{
    EXPECT_EQ(tbl_ptr->get_language_as_string(), "English");
    tbl_ptr->set_language(TABLE_FRENCH);
    EXPECT_EQ(tbl_ptr->get_language_as_string(), "French");

    EXPECT_FLOAT_EQ(tbl_ptr->z_min, (float) IODE_NAN);
    EXPECT_FLOAT_EQ(tbl_ptr->z_max, (float) IODE_NAN);
    EXPECT_FLOAT_EQ(tbl_ptr->y_min, (float) IODE_NAN);
    EXPECT_FLOAT_EQ(tbl_ptr->y_max, (float) IODE_NAN);
    tbl_ptr->z_min = 0;
    tbl_ptr->z_max = 10;
    tbl_ptr->y_min = 0;
    tbl_ptr->y_max = 100;
    EXPECT_FLOAT_EQ(tbl_ptr->z_min, 0.);
    EXPECT_FLOAT_EQ(tbl_ptr->z_max, 10.);
    EXPECT_FLOAT_EQ(tbl_ptr->y_min, 0.);
    EXPECT_FLOAT_EQ(tbl_ptr->y_max, 100.);

    EXPECT_EQ(tbl_ptr->attribute, '\0');
    // TODO : test setAttribute()

    EXPECT_EQ(tbl_ptr->get_text_alignment(), TABLE_TEXT_LEFT);
    tbl_ptr->set_text_alignment(TABLE_TEXT_RIGHT);
    EXPECT_EQ(tbl_ptr->get_text_alignment(), TABLE_TEXT_RIGHT);

    EXPECT_EQ(tbl_ptr->chart_box, '\0');
    // TODO : test setGraphBox()

    EXPECT_EQ(tbl_ptr->chart_shadow, '\0');
    // TODO : test setGraphShadow()

    EXPECT_EQ(tbl_ptr->get_graph_axis(), TABLE_GRAPH_VALUES);
    tbl_ptr->set_graph_axis(TABLE_GRAPH_PERCENT);
    EXPECT_EQ(tbl_ptr->get_graph_axis(), TABLE_GRAPH_PERCENT);

    EXPECT_EQ(tbl_ptr->get_gridx(), TABLE_GRAPH_MAJOR);
    tbl_ptr->set_gridx(TABLE_GRAPH_MINOR);
    EXPECT_EQ(tbl_ptr->get_gridx(), TABLE_GRAPH_MINOR);

    EXPECT_EQ(tbl_ptr->get_gridy(), TABLE_GRAPH_MAJOR);
    tbl_ptr->set_gridy(TABLE_GRAPH_MINOR);
    EXPECT_EQ(tbl_ptr->get_gridy(), TABLE_GRAPH_MINOR);
}

TEST_F(TablesTest, Divider)
{
    std::string content;
    std::string expected_content;
    int nb_cells = tbl_ptr->nb_columns;

    // get divider line
    TableLine& divider_line = tbl_ptr->divider_line;
    EXPECT_EQ(divider_line.get_type(), TABLE_LINE_CELL);

    // first cell
    TableCell& first_cell = divider_line.cells[0];
    EXPECT_EQ(first_cell.get_type(), TABLE_CELL_LEC);
    EXPECT_EQ((int) first_cell.get_align(), TABLE_CELL_DECIMAL);
    EXPECT_EQ(first_cell.is_bold(), false);
    EXPECT_EQ(first_cell.is_italic(), false);
    EXPECT_EQ(first_cell.is_underline(), false);
    expected_content = "1";
    content = first_cell.get_content(false);
    EXPECT_EQ(content, expected_content);

    // second cell
    TableCell& second_cell = divider_line.cells[1];
    EXPECT_EQ(second_cell.get_type(), TABLE_CELL_LEC);
    EXPECT_EQ((int) second_cell.get_align(), TABLE_CELL_DECIMAL);
    EXPECT_EQ(second_cell.is_bold(), false);
    EXPECT_EQ(second_cell.is_italic(), false);
    EXPECT_EQ(second_cell.is_underline(), false);
    expected_content = "PC";
    content = second_cell.get_content(false);
    EXPECT_EQ(content, expected_content);

    // update first cell
    std::string new_content = "0.5";
    first_cell.set_content(new_content);
    content = first_cell.get_content(false);
    EXPECT_EQ(content, new_content);
    content = tbl_ptr->divider_line.cells[0].get_content(false);
    EXPECT_EQ(content, new_content);

    // update second cell
    std::string new_lec = "GOSG";
    second_cell.set_content(new_lec);
    content = second_cell.get_content(false);
    EXPECT_EQ(content, new_lec);
    content = tbl_ptr->divider_line.cells[1].get_content(false);
    EXPECT_EQ(content, new_lec);
}

TEST_F(TablesTest, LineTitle)
{
    int new_pos;
    std::string expected_title = "Compte de l'ensemble des administrations publiques";

    // get line title
    TableLine& line_title = tbl_ptr->lines[0];

    // get content
    EXPECT_EQ(line_title.get_type(), TableLineType::TABLE_LINE_TITLE);
    std::string title = tbl_ptr->get_title(0);
    EXPECT_EQ(title, expected_title + " ");

    // set content
    std::string new_title = "New Title with special characters !@µèéï";
    tbl_ptr->set_title(0, new_title);
    title = tbl_ptr->get_title(0);
    EXPECT_EQ(title, new_title);

    // add
    int nb_lines = (int) tbl_ptr->lines.size();
    new_title = "New title";
    TableLine* new_line_title = tbl_ptr->add_title(new_title);
    EXPECT_EQ(tbl_ptr->lines.size(), nb_lines + 1);
    new_pos = (int) tbl_ptr->lines.size() - 1;
    title = tbl_ptr->get_title(new_pos);
    EXPECT_EQ(title, new_title);

    // delete
    tbl_ptr->remove_line(new_pos);
    EXPECT_EQ(tbl_ptr->lines.size(), nb_lines);

    // insert 
    new_line_title = tbl_ptr->insert_title(25, new_title, true);
    EXPECT_EQ(tbl_ptr->lines.size(), nb_lines + 1);
    new_pos = 26;
    title = tbl_ptr->get_title(new_pos);
    EXPECT_EQ(title, new_title);
}


TEST_F(TablesTest, LineCells)
{
    int nb_cells = tbl_ptr->nb_columns;
    TableLineType expected_type = TABLE_LINE_CELL;
    TableCell* first_cell;
    TableCell* second_cell;

    // first CELL line
    TableLine& first_line = tbl_ptr->lines[1];
    EXPECT_EQ(first_line.get_type(), expected_type);
    EXPECT_EQ(first_line.get_graph_type(), TABLE_GRAPH_LINE);
    EXPECT_FALSE(first_line.right_axis);
    first_line.set_graph_type(TABLE_GRAPH_BAR);
    EXPECT_EQ(first_line.get_graph_type(), TABLE_GRAPH_BAR);
    EXPECT_EQ(tbl_ptr->lines[1].get_graph_type(), TABLE_GRAPH_BAR);
    // ---- column 0
    first_cell = &first_line.cells[0];
    EXPECT_EQ(first_cell->get_type(), TABLE_CELL_STRING);
    EXPECT_EQ(first_cell->get_align(), TABLE_CELL_LEFT);
    EXPECT_FALSE(first_cell->is_bold());
    EXPECT_TRUE(first_cell->is_italic());
    EXPECT_FALSE(first_cell->is_underline());
    EXPECT_EQ(first_cell->get_content_utf8(false), "(divisé par les prix à la consommation)");
    EXPECT_EQ(first_cell->get_content_utf8(true), "\"(divisé par les prix à la consommation)\"");
    // ---- column 1
    second_cell = &first_line.cells[1];
    EXPECT_EQ(second_cell->get_type(), TABLE_CELL_STRING);
    EXPECT_EQ((int) second_cell->get_align(), TABLE_CELL_LEFT);
    EXPECT_FALSE(second_cell->is_bold());
    EXPECT_FALSE(second_cell->is_italic());
    EXPECT_FALSE(second_cell->is_underline());
    EXPECT_EQ(second_cell->get_content(false), "");

    // second CELL line
    TableLine& second_line = tbl_ptr->lines[3];
    EXPECT_EQ(second_line.get_type(), expected_type);
    EXPECT_EQ(second_line.get_graph_type(), TABLE_GRAPH_LINE);
    EXPECT_FALSE(second_line.right_axis);
    // ---- column 0
    first_cell = &second_line.cells[0];
    EXPECT_EQ(first_cell->get_type(), TABLE_CELL_STRING);
    EXPECT_EQ(first_cell->get_align(), TABLE_CELL_LEFT);
    EXPECT_FALSE(first_cell->is_bold());
    EXPECT_FALSE(first_cell->is_italic());
    EXPECT_FALSE(first_cell->is_underline());
    EXPECT_EQ(first_cell->get_content(false), " ");
    // ---- column 1
    second_cell = &second_line.cells[1];
    EXPECT_EQ(second_cell->get_type(), TABLE_CELL_STRING);
    EXPECT_EQ(second_cell->get_align(), TABLE_CELL_CENTER);
    EXPECT_FALSE(second_cell->is_bold());
    EXPECT_FALSE(second_cell->is_italic());
    EXPECT_FALSE(second_cell->is_underline());
    EXPECT_EQ(second_cell->get_content(false), "#s");

    // third CELL line
    TableLine& third_line = tbl_ptr->lines[5];
    EXPECT_EQ(third_line.get_type(), expected_type);
    EXPECT_EQ(third_line.get_graph_type(), TABLE_GRAPH_LINE);
    EXPECT_FALSE(third_line.right_axis);
    // ---- column 0
    first_cell = &third_line.cells[0];
    EXPECT_EQ(first_cell->get_type(), TABLE_CELL_STRING);
    EXPECT_EQ(first_cell->get_align(), TABLE_CELL_LEFT);
    EXPECT_TRUE(first_cell->is_bold());
    EXPECT_FALSE(first_cell->is_italic());
    EXPECT_FALSE(first_cell->is_underline());
    EXPECT_EQ(first_cell->get_content_utf8(false), "Recettes courantes");
    // ---- column 1
    second_cell = &third_line.cells[1];
    EXPECT_EQ(second_cell->get_type(), TABLE_CELL_LEC);
    EXPECT_EQ(second_cell->get_align(), TABLE_CELL_DECIMAL);
    EXPECT_FALSE(second_cell->is_bold());
    EXPECT_FALSE(second_cell->is_italic());
    EXPECT_FALSE(second_cell->is_underline());
    EXPECT_EQ(second_cell->get_content(false), "GOSG+YDTG+IT+YSSG+COTRES+OCUG+RIDG");

    // fifth CELL line
    TableLine& fifth_line = tbl_ptr->lines[7];
    EXPECT_EQ(fifth_line.get_type(), expected_type);
    EXPECT_EQ(fifth_line.get_graph_type(), TABLE_GRAPH_LINE);
    EXPECT_FALSE(fifth_line.right_axis);
    // ---- column 0
    first_cell = &fifth_line.cells[0];
    EXPECT_EQ(first_cell->get_type(), TABLE_CELL_STRING);
    EXPECT_EQ(first_cell->get_align(), TABLE_CELL_LEFT);
    EXPECT_FALSE(first_cell->is_bold());
    EXPECT_FALSE(first_cell->is_italic());
    EXPECT_FALSE(first_cell->is_underline());
    EXPECT_EQ(first_cell->get_content_utf8(false), "       1. Excédent brut d'exploitation");
    // ---- column 1
    second_cell = &fifth_line.cells[1];
    EXPECT_EQ(second_cell->get_type(), TABLE_CELL_LEC);
    EXPECT_EQ(second_cell->get_align(), TABLE_CELL_DECIMAL);
    EXPECT_FALSE(second_cell->is_bold());
    EXPECT_FALSE(second_cell->is_italic());
    EXPECT_FALSE(second_cell->is_underline());
    EXPECT_EQ(second_cell->get_content(false), "GOSG");

    // is bold, italic, underline ?
    first_cell->set_align(TABLE_CELL_LEFT);
    first_cell->set_bold(true);
    first_cell->set_italic(true);
    first_cell = &(tbl_ptr->lines[7].cells[0]);
    EXPECT_EQ(first_cell->get_align(), TABLE_CELL_LEFT);
    EXPECT_TRUE(first_cell->is_bold());
    EXPECT_TRUE(first_cell->is_italic());
    EXPECT_FALSE(first_cell->is_underline());

    // update cells of a line
    TableLine& updated_fifth_line = tbl_ptr->lines[7];
    // ---- column 0
    first_cell = &updated_fifth_line.cells[0];
    first_cell->set_text(" -- DTH -- ");
    EXPECT_EQ(first_cell->get_content(false), " -- DTH -- ");
    EXPECT_EQ(tbl_ptr->lines[7].cells[0].get_content(false), " -- DTH -- ");
    // ---- column 1
    second_cell = &updated_fifth_line.cells[1];
    second_cell->set_lec_utf8("DTH");
    EXPECT_EQ(second_cell->get_content(false), "DTH");
    EXPECT_EQ(tbl_ptr->lines[7].cells[1].get_content(false), "DTH");

    // add - delete - insert
    int new_pos;
    std::string first_cell_content = third_line.cells[0].get_content(false);      // string cell
    std::string second_cell_content = third_line.cells[1].get_content(false);     // LEC cell

    // ---- add line
    int nb_lines = (int) tbl_ptr->lines.size();
    TableLine* new_line = tbl_ptr->add_line_with_cells();
    new_pos = (int) tbl_ptr->lines.size() - 1;
    EXPECT_EQ(tbl_ptr->lines.size(), nb_lines + 1);

    first_cell = &new_line->cells[0];
    first_cell->set_text(first_cell_content);
    EXPECT_EQ(tbl_ptr->lines[new_pos].cells[0].get_type(), TABLE_CELL_STRING);
    EXPECT_EQ(tbl_ptr->lines[new_pos].cells[0].get_content_utf8(true), "\"" + first_cell_content + "\"");

    second_cell = &new_line->cells[1];
    second_cell->set_lec_utf8(second_cell_content);
    EXPECT_EQ(tbl_ptr->lines[new_pos].cells[1].get_type(), TABLE_CELL_LEC);
    EXPECT_EQ(tbl_ptr->lines[new_pos].cells[1].get_content_utf8(false), second_cell_content);

    // ---- delete line
    tbl_ptr->remove_line(new_pos);
    EXPECT_EQ(tbl_ptr->lines.size(), nb_lines);

    // ---- insert line
    TableLine* new_line_cell = tbl_ptr->insert_line_with_cells(25, true);
    new_pos = 26;
    EXPECT_EQ(tbl_ptr->lines.size(), nb_lines + 1);

    // Rule: If the content starts with a double quotes, we assume it is a string cell. 
    //       Otherwise, it is a LEC cell.
    new_line_cell->cells[0].set_content("\"" + first_cell_content + "\"");
    EXPECT_EQ(tbl_ptr->lines[new_pos].cells[0].get_type(), TABLE_CELL_STRING);
    EXPECT_EQ(tbl_ptr->lines[new_pos].cells[0].get_content_utf8(true), "\"" + first_cell_content + "\"");

    // set_text() forces the cell to become a string cell
    new_line_cell->cells[0].set_text(first_cell_content);
    EXPECT_EQ(tbl_ptr->lines[new_pos].cells[0].get_type(), TABLE_CELL_STRING);
    EXPECT_EQ(tbl_ptr->lines[new_pos].cells[0].get_content_utf8(false),  first_cell_content);

    // set_lec_utf8 forces the cell to become a LEC cell
    new_line_cell->cells[1].set_lec_utf8(second_cell_content);
    EXPECT_EQ(tbl_ptr->lines[new_pos].cells[1].get_type(), TABLE_CELL_LEC);
    EXPECT_EQ(tbl_ptr->lines[new_pos].cells[1].get_content_utf8(false), second_cell_content);
}

TEST_F(TablesTest, LineSeparator)
{
    int new_pos;
    std::vector<int> line_positions = {2, 4, 26, 30};

    for (const int row: line_positions) 
        EXPECT_EQ(tbl_ptr->lines[row].get_type(), TABLE_LINE_SEP);

    // add
    int nb_lines = (int) tbl_ptr->lines.size();
    TableLine* new_line = tbl_ptr->add_line_separator();
    new_pos = (int) tbl_ptr->lines.size() - 1;
    EXPECT_EQ(tbl_ptr->lines.size(), nb_lines + 1);
    EXPECT_EQ(tbl_ptr->lines[new_pos].get_type(), TABLE_LINE_SEP);

    // delete
    tbl_ptr->remove_line(new_pos);
    EXPECT_EQ(tbl_ptr->lines.size(), nb_lines);

    // insert 
    TableLine* line_inserted = tbl_ptr->insert_line_separator(25, true);
    new_pos = 26;
    EXPECT_EQ(tbl_ptr->lines.size(), nb_lines + 1);
    EXPECT_EQ(tbl_ptr->lines[new_pos].get_type(), TABLE_LINE_SEP);
}

TEST_F(TablesTest, LineMode)
{
    int new_pos;

    EXPECT_EQ(tbl_ptr->lines[27].get_type(), TABLE_LINE_MODE);

    // add
    int nb_lines = (int) tbl_ptr->lines.size();
    TableLine* new_line = tbl_ptr->add_line_mode();
    new_pos = (int) tbl_ptr->lines.size() - 1;
    EXPECT_EQ(tbl_ptr->lines.size(), nb_lines + 1);
    EXPECT_EQ(tbl_ptr->lines[new_pos].get_type(), TABLE_LINE_MODE);

    // delete
    tbl_ptr->remove_line(new_pos);
    EXPECT_EQ(tbl_ptr->lines.size(), nb_lines);

    // insert 
    TableLine* line_inserted = tbl_ptr->insert_line_mode(25, true);
    new_pos = 26;
    EXPECT_EQ(tbl_ptr->lines.size(), nb_lines + 1);
    EXPECT_EQ(tbl_ptr->lines[new_pos].get_type(), TABLE_LINE_MODE);
}

TEST_F(TablesTest, LineFiles)
{
    int new_pos;

    EXPECT_EQ(tbl_ptr->lines[28].get_type(), TABLE_LINE_FILES);

    // add
    int nb_lines = (int) tbl_ptr->lines.size();
    TableLine* new_line = tbl_ptr->add_line_files();
    new_pos = (int) tbl_ptr->lines.size() - 1;
    EXPECT_EQ(tbl_ptr->lines.size(), nb_lines + 1);
    EXPECT_EQ(tbl_ptr->lines[new_pos].get_type(), TABLE_LINE_FILES);

    // delete
    tbl_ptr->remove_line(new_pos);
    EXPECT_EQ(tbl_ptr->lines.size(), nb_lines);

    // insert 
    TableLine* line_inserted = tbl_ptr->insert_line_files(25, true);
    new_pos = 26;
    EXPECT_EQ(tbl_ptr->lines.size(), nb_lines + 1);
    EXPECT_EQ(tbl_ptr->lines[new_pos].get_type(), TABLE_LINE_FILES);
}

TEST_F(TablesTest, LineDate)
{
    int new_pos;

    EXPECT_EQ(tbl_ptr->lines[29].get_type(), TABLE_LINE_DATE);

    // add
    int nb_lines = (int) tbl_ptr->lines.size();
    TableLine* new_line = tbl_ptr->add_line_date();
    new_pos = (int) tbl_ptr->lines.size() - 1;
    EXPECT_EQ(tbl_ptr->lines.size(), nb_lines + 1);
    EXPECT_EQ(tbl_ptr->lines[new_pos].get_type(), TABLE_LINE_DATE);

    // delete
    tbl_ptr->remove_line(new_pos);
    EXPECT_EQ(tbl_ptr->lines.size(), nb_lines);

    // insert 
    TableLine* line_inserted = tbl_ptr->insert_line_date(25, true);
    new_pos = 26;
    EXPECT_EQ(tbl_ptr->lines.size(), nb_lines + 1);
    EXPECT_EQ(tbl_ptr->lines[new_pos].get_type(), TABLE_LINE_DATE);
}

// The 32-bit structs written in binary files (.tbl) must not contain uninitialized memory.
// Old 32-bit versions of IODE keep the pointer TableLine32::cells read from the file for lines
// other than CELL and TITLE lines and free it when the table is deleted (access violation).
TEST_F(TablesTest, Convert64To32BitsNoUninitializedMemory)
{
    // GFRPC contains TITLE, CELL, SEP, MODE, FILES and DATE lines
    std::set<TableLineType> line_types;
    for(TableLine& line : tbl_ptr->lines)
        line_types.insert(line.get_type());
    EXPECT_TRUE(line_types.contains(TABLE_LINE_TITLE));
    EXPECT_TRUE(line_types.contains(TABLE_LINE_CELL));
    EXPECT_TRUE(line_types.contains(TABLE_LINE_SEP));
    EXPECT_TRUE(line_types.contains(TABLE_LINE_MODE));
    EXPECT_TRUE(line_types.contains(TABLE_LINE_FILES));
    EXPECT_TRUE(line_types.contains(TABLE_LINE_DATE));

    // table
    Table32 tbl32 = tbl_ptr->convert_64_to_32bits();
    EXPECT_EQ(tbl32.lines, 0);
    EXPECT_EQ(tbl32.nb_lines, (short) tbl_ptr->lines.size());
    EXPECT_EQ(tbl32.nb_columns, (short) tbl_ptr->nb_columns);
    EXPECT_EQ(tbl32.divider_line.cells, 0);
    EXPECT_EQ(tbl32.divider_line.unused, 0);
    EXPECT_EQ(tbl32.divider_line.pad[0], '\0');
    for(int k = 0; k < (int) sizeof(tbl32.pad); k++)
        EXPECT_EQ(tbl32.pad[k], '\0');

    // lines
    for(int i = 0; i < (int) tbl_ptr->lines.size(); i++)
    {
        TableLine& line = tbl_ptr->lines[i];
        TableLine32 line32 = line.convert_64_to_32bits();
        EXPECT_EQ(line32.cells, 0) << "line " << i;
        EXPECT_EQ(line32.type, (char) line.get_type()) << "line " << i;
        EXPECT_EQ(line32.graph_type, (char) line.get_graph_type()) << "line " << i;
        EXPECT_EQ(line32.right_axis, line.right_axis ? 1 : 0) << "line " << i;
        EXPECT_EQ(line32.unused, 0) << "line " << i;
        EXPECT_EQ(line32.pad[0], '\0') << "line " << i;

        // cells
        for(int j = 0; j < (int) line.cells.size(); j++)
        {
            TableCell& cell = line.cells[j];
            TableCell32 cell32 = cell.convert_64_to_32bits();
            EXPECT_TRUE(cell32.content == 0 || cell32.content == 1) << "line " << i << ", cell " << j;
            EXPECT_EQ(cell32.type, (char) cell.get_type()) << "line " << i << ", cell " << j;
            EXPECT_EQ(cell32.pad[0], '\0') << "line " << i << ", cell " << j;
            EXPECT_EQ(cell32.pad[1], '\0') << "line " << i << ", cell " << j;
        }
    }
}

TEST_F(TablesTest, ListCoefficients)
{
    Table table1 = global_ws_tbl->get("ANAKNFF");    
    TableLine& line_5 = table1.lines[5];
    EXPECT_EQ(line_5.get_type(), TABLE_LINE_CELL);
    TableCell& first_cell = line_5.cells[0];
    EXPECT_EQ(first_cell.get_content(false), "Output gap ");
    TableCell& second_cell = line_5.cells[1];
    EXPECT_EQ(second_cell.get_content(false), "knff1*ln (QAFF_/(Q_F+Q_I))");

    std::vector<std::string> expected_coeffs = { "knff1" };
    std::vector<std::string> coeffs = second_cell.get_coefficients_from_lec();
    EXPECT_EQ(coeffs, expected_coeffs);
}

TEST_F(TablesTest, ListVariables)
{
    Table table1 = global_ws_tbl->get("ANAKNFF");    
    TableLine& line_5 = table1.lines[5];
    EXPECT_EQ(line_5.get_type(), TABLE_LINE_CELL);
    TableCell& first_cell = line_5.cells[0];
    EXPECT_EQ(first_cell.get_content(false), "Output gap ");
    TableCell& second_cell = line_5.cells[1];
    EXPECT_EQ(second_cell.get_content(false), "knff1*ln (QAFF_/(Q_F+Q_I))");

    std::vector<std::string> expected_vars = { "QAFF_", "Q_F", "Q_I" };
    std::vector<std::string> vars = second_cell.get_variables_from_lec();
    EXPECT_EQ(vars, expected_vars);
}

TEST_F(TablesTest, Hash)
{
    std::hash<Table> table_hasher;
    std::size_t hash_original;
    std::size_t hash_before;
    std::size_t hash_after;
    Table* table_before = nullptr;

    hash_before = table_hasher(*tbl_ptr);
    hash_original = hash_before;

    // same table
    Table same_table = global_ws_tbl->get("GFRPC");
    EXPECT_EQ(*tbl_ptr, same_table);
    hash_after = table_hasher(same_table);
    EXPECT_EQ(hash_before, hash_after);

    // different title
    table_before = new Table(*tbl_ptr);
    std::string title = tbl_ptr->get_title(0);
    std::string new_title = "New Title";
    tbl_ptr->set_title(0, new_title);
    EXPECT_NE(*tbl_ptr, *table_before);
    hash_after = table_hasher(*tbl_ptr);
    EXPECT_NE(hash_before, hash_after);
    delete table_before;

    // different cell
    table_before = new Table(*tbl_ptr);
    int nb_cells = tbl_ptr->nb_columns;
    TableLine& line = tbl_ptr->lines[5];
    hash_before = hash_after;
    std::string cell_content = line.cells[0].get_content(false);
    line.cells[0].set_text("Nouvelles recettes");
    EXPECT_NE(*tbl_ptr, *table_before);
    hash_after = table_hasher(*tbl_ptr);
    EXPECT_NE(hash_before, hash_after);
    delete table_before;

    table_before = new Table(*tbl_ptr);
    hash_before = hash_after;
    std::string lec_content = line.cells[1].get_content(false);
    line.cells[1].set_lec_utf8("GOSG+YDTG+IT+YSSG+COTRES+OCUG");
    EXPECT_NE(*tbl_ptr, *table_before);
    hash_after = table_hasher(*tbl_ptr);
    EXPECT_NE(hash_before, hash_after);
    delete table_before;

    // return to original title and cell content
    tbl_ptr->set_title(0, title);
    line.cells[0].set_text(cell_content);
    line.cells[1].set_lec_utf8(lec_content);
    EXPECT_EQ(*tbl_ptr, same_table);
    hash_after = table_hasher(*tbl_ptr);
    EXPECT_EQ(hash_original, hash_after);
}
