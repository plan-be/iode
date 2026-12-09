#include "pch.h"
#include "api/objs/pack.h"          // P_create(), P_get_ptr(), P_free()
#include "api/objs/old_structs.h"   // CLEC_6_68


// Serializes clec in the binary format of IODE 6.68 and checks that:
//  - the table of names contains expected_names
//  - the attribute pos_in_clec_names of each coefficient and variable in the executable bytecode
//    is the position of its name in that table
static void check_clec_names_positions(const CLEC& clec, const std::vector<std::string>& expected_names)
{
    char* pack = (char*) P_create();
    ASSERT_TRUE(clec.to_binary(&pack));
    CLEC_6_68* bin = (CLEC_6_68*) P_get_ptr(pack, 0);
    ASSERT_TRUE(bin != nullptr);

    // table of names
    ASSERT_EQ(bin->nb_names, (short) expected_names.size());
    for(int i = 0; i < bin->nb_names; i++)
        EXPECT_EQ(std::string(bin->lnames[i].name), expected_names[i]);

    // executable bytecode
    unsigned char* exec = (unsigned char*) bin + bin->tot_lg - bin->exec_lg;
    int offset = 0;
    int nb_names_checked = 0;
    for(const ATOMIC_LEC& al : clec.v_expression)
    {
        if(std::holds_alternative<LEC_OTHER>(al) && std::get<LEC_OTHER>(al).type == L_EOE)
            break;

        // the name of a coefficient or variable is not stored in the element:
        // it is clec.v_names[pos_in_clec_names]
        short al_pos = -1;
        if(std::holds_alternative<LEC_COEF>(al))
            al_pos = std::get<LEC_COEF>(al).pos_in_clec_names;
        else if(std::holds_alternative<LEC_VAR>(al))
            al_pos = std::get<LEC_VAR>(al).pos_in_clec_names;

        if(al_pos >= 0)
        {
            ASSERT_LT(al_pos, (short) clec.v_names.size());
            std::string name = clec.v_names[al_pos];

            // 1 byte for the type, then CVAR (pos_in_clec_names is the first member)
            EXPECT_EQ((int) exec[offset], atomic_lec_type(al));
            short pos;
            memcpy(&pos, exec + offset + 1, sizeof(short));
            EXPECT_EQ(pos, al_pos);
            EXPECT_GE(pos, 0);
            EXPECT_LT(pos, bin->nb_names);
            if(pos >= 0 && pos < bin->nb_names)
                EXPECT_EQ(std::string(bin->lnames[pos].name), name);
            nb_names_checked++;
        }

        offset += std::visit([](auto& arg) { return (int) arg.get_binary_length(); }, al);
    }
    EXPECT_EQ(offset, bin->exec_lg);
    EXPECT_GT(nb_names_checked, 0);

    P_free(pack);
}


class LecTest : public TestAbstract, public ::testing::Test 
{
protected:
    void SetUp() override
    {
        global_ws_var->load(str_input_test_dir + "a.var");
    }

    // void TearDown() override {}
};


TEST_F(LecTest, CLEC_Compile)
{
    print_test_title("Tests CLEC compile");

    std::string lec = "A + 1";
    std::shared_ptr<CLEC> clec = nullptr;
    
    create_dummy_lists_and_vars();

    Variable A = global_ws_var->get("A");
    Variable B = global_ws_var->get("B");

    clec = std::make_shared<CLEC>(lec);
    EXPECT_EQ(clec->duplicated_endo, false);
    EXPECT_EQ(clec->v_expression.size(), 3);
    EXPECT_EQ(clec->v_var_names.size(), 1);
    EXPECT_TRUE(clec->v_coeff_names.empty());
    EXPECT_TRUE(lec_contains(clec, "A"));
    
    // Using macros in LEC
    clec = std::make_shared<CLEC>("1 + vmax($LST1)");
    EXPECT_EQ(clec->v_var_names.size(), 2);
    EXPECT_TRUE(clec->v_coeff_names.empty());
    EXPECT_TRUE(lec_contains(clec, "A"));
    EXPECT_TRUE(lec_contains(clec, "B"));

    clec = std::make_shared<CLEC>("1 + vmax($LST2)");
    EXPECT_EQ(clec->v_var_names.size(), 2);
    EXPECT_TRUE(clec->v_coeff_names.empty());
    EXPECT_TRUE(lec_contains(clec, "A"));
    EXPECT_TRUE(lec_contains(clec, "B"));
}

TEST_F(LecTest, CLEC_Copy)
{
    print_test_title("Tests CLEC copy");

    std::string lec = "A + 1";
    std::shared_ptr<CLEC> clec = std::make_shared<CLEC>(lec);
    std::shared_ptr<CLEC> copy_clec = std::make_shared<CLEC>(*clec);

    EXPECT_TRUE(copy_clec != nullptr);
    EXPECT_EQ(copy_clec->duplicated_endo, clec->duplicated_endo);
    EXPECT_EQ(copy_clec->v_expression.size(), clec->v_expression.size());
    EXPECT_EQ(*copy_clec, *clec);
    for(size_t i = 0; i < clec->v_expression.size(); ++i)
        EXPECT_EQ(copy_clec->v_expression[i], clec->v_expression[i]);

    CLEC assigned("B + 2");
    assigned = *clec;
    EXPECT_EQ(assigned, *clec);
    for(size_t i = 0; i < clec->v_expression.size(); ++i)
        EXPECT_EQ(assigned.v_expression[i], clec->v_expression[i]);
    EXPECT_EQ(copy_clec->v_var_names, clec->v_var_names);
    EXPECT_EQ(copy_clec->v_coeff_names, clec->v_coeff_names);
}

TEST_F(LecTest, AtomicLEC_Equality)
{
    LEC_CONST_REAL one(1.0);
    LEC_CONST_REAL same(1.0);
    LEC_CONST_REAL different(2.0);

    EXPECT_EQ(one, same);
    EXPECT_NE(one, different);
}

TEST_F(LecTest, ExecutionStackCapacity)
{
    LECStack stack;
    for(int i = 0; i < 1000; i++)
        stack.push_back(static_cast<double>(i));

    EXPECT_DOUBLE_EQ(stack.back(), 999.0);
    EXPECT_THROW(stack.push_back(1000.0), std::overflow_error);
    EXPECT_DOUBLE_EQ(stack.back(), 999.0);

    stack.pop_back();
    EXPECT_NO_THROW(stack.push_back(1000.0));
    EXPECT_DOUBLE_EQ(stack.back(), 1000.0);
}

TEST_F(LecTest, CLEC_NameTypes)
{
    CLEC clec("A + alpha * B + alpha + beta + A");
    EXPECT_EQ(clec.get_variables(), (std::vector<std::string>{"A", "B"}));
    EXPECT_EQ(clec.get_scalars(), (std::vector<std::string>{"alpha", "beta"}));
    EXPECT_EQ(clec.v_var_names[0], "A");
    EXPECT_EQ(clec.v_coeff_names[0], "alpha");

    CLEC copy(clec);
    EXPECT_EQ(copy, clec);
    EXPECT_EQ(copy.v_var_names, clec.v_var_names);
    EXPECT_EQ(copy.v_coeff_names, clec.v_coeff_names);
}

TEST_F(LecTest, CLEC_BinaryNamesPositions)
{
    // LEC expression: names in order of first appearance, coefficients and variables mixed
    CLEC clec("A + alpha * B + alpha + beta + A");
    std::vector<std::string> expected_names = {"A", "alpha", "B", "beta"};
    EXPECT_EQ(clec.v_names, expected_names);
    check_clec_names_positions(clec, expected_names);

    // lagged and timed variables share the position of their name
    CLEC clec_lag("B[-1] + A + B[2000Y1] + A[-2]");
    check_clec_names_positions(clec_lag, {"B", "A"});

    // copy and assignment keep the names and their positions
    CLEC copy(clec);
    EXPECT_EQ(copy.v_names, expected_names);
    check_clec_names_positions(copy, expected_names);
    CLEC assigned("Z + 1");
    assigned = clec;
    EXPECT_EQ(assigned.v_names, expected_names);
    check_clec_names_positions(assigned, expected_names);

    // equation (inverted): names of the LHS then the new names of the RHS
    // -> the positions in the RHS must take the names of the LHS into account
    CLEC clec_eq("ln A := c1 + c2 * ln B + c3 * C[-1] + c1 * B", "A");
    EXPECT_FALSE(clec_eq.duplicated_endo);
    expected_names = {"A", "c1", "c2", "B", "c3", "C"};
    EXPECT_EQ(clec_eq.v_names, expected_names);
    check_clec_names_positions(clec_eq, expected_names);

    // equation with a duplicated endogenous variable (LHS - RHS)
    CLEC clec_dup("A + k1 := c1 + c2 * A + B", "A");
    EXPECT_TRUE(clec_dup.duplicated_endo);
    expected_names = {"A", "k1", "c1", "c2", "B"};
    EXPECT_EQ(clec_dup.v_names, expected_names);
    check_clec_names_positions(clec_dup, expected_names);
}

// Serializes clec with CLEC::to_binary() and returns a copy of the serialized bytes
// (tot_lg bytes: the pack element may be longer)
static std::vector<char> clec_to_bytes(const CLEC& clec)
{
    char* pack = (char*) P_create();
    EXPECT_TRUE(clec.to_binary(&pack));
    char* ptr = (char*) P_get_ptr(pack, 0);
    long tot_lg;
    memcpy(&tot_lg, ptr + offsetof(CLEC_6_68, tot_lg), sizeof(long));
    EXPECT_LE(tot_lg, (long) P_get_len(pack, 0));
    std::vector<char> bytes(ptr, ptr + tot_lg);
    P_free(pack);
    return bytes;
}

// Checks that binary_to_clec() rebuilds clec from its binary form:
//  - same names and same elements (without the parentheses, which are not saved)
//  - serializing the rebuilt CLEC gives the same binary form
//  - same results when executed on the whole sample
static void check_binary_to_clec(const CLEC& clec)
{
    std::vector<char> bytes = clec_to_bytes(clec);
    std::shared_ptr<CLEC> rebuilt = binary_to_clec(bytes.data());
    ASSERT_TRUE(rebuilt != nullptr);

    EXPECT_EQ(rebuilt->duplicated_endo, clec.duplicated_endo);
    EXPECT_EQ(rebuilt->v_names, clec.v_names);
    EXPECT_EQ(rebuilt->v_var_names, clec.v_var_names);
    EXPECT_EQ(rebuilt->v_coeff_names, clec.v_coeff_names);
#if DEBUG
    EXPECT_TRUE(rebuilt->lec.empty());
#endif
    EXPECT_TRUE(rebuilt->smpl_ptr == nullptr);

    // same elements, except the parentheses and the lengths of the sub-expressions
    // of the time functions (counted without the parentheses)
    std::vector<ATOMIC_LEC> expected;
    for(const ATOMIC_LEC& al : clec.v_expression)
    {
        int type = atomic_lec_type(al);
        if(type != L_OPENP && type != L_CLOSEP && type != L_EOE)
            expected.push_back(al);
    }
    ASSERT_EQ(rebuilt->v_expression.size(), expected.size());
    for(size_t i = 0; i < expected.size(); i++)
    {
        const ATOMIC_LEC& al = rebuilt->v_expression[i];
        const ATOMIC_LEC& al_expected = expected[i];
        ASSERT_EQ(al.index(), al_expected.index()) << "element " << i;
        if(std::holds_alternative<LEC_TFN>(al))
        {
            const LEC_TFN& tfn = std::get<LEC_TFN>(al);
            const LEC_TFN& tfn_expected = std::get<LEC_TFN>(al_expected);
            EXPECT_EQ(tfn.type, tfn_expected.type);
            EXPECT_EQ(tfn.nb_args, tfn_expected.nb_args);
            EXPECT_EQ(tfn.binary_length_args, tfn_expected.binary_length_args);
        }
        else if(std::holds_alternative<LEC_MTFN>(al))
        {
            const LEC_MTFN& mtfn = std::get<LEC_MTFN>(al);
            const LEC_MTFN& mtfn_expected = std::get<LEC_MTFN>(al_expected);
            EXPECT_EQ(mtfn.type, mtfn_expected.type);
            EXPECT_EQ(mtfn.nb_args, mtfn_expected.nb_args);
            EXPECT_EQ(mtfn.nv_args, mtfn_expected.nv_args);
            EXPECT_TRUE(std::ranges::equal(mtfn.binary_lengths_args(), mtfn_expected.binary_lengths_args()));
        }
        else if(std::holds_alternative<LEC_FN>(al))
        {
            EXPECT_EQ(al, al_expected) << "element " << i;
            EXPECT_EQ(std::get<LEC_FN>(al).nb_args, std::get<LEC_FN>(al_expected).nb_args);
        }
        else
            EXPECT_EQ(al, al_expected) << "element " << i;
    }

    // serializing the rebuilt CLEC gives the same binary form
    std::vector<char> rebuilt_bytes = clec_to_bytes(*rebuilt);
    ASSERT_EQ(rebuilt_bytes.size(), bytes.size());
    std::shared_ptr<CLEC> rebuilt_twice = binary_to_clec(rebuilt_bytes.data());
    EXPECT_EQ(*rebuilt_twice, *rebuilt);
    EXPECT_EQ(rebuilt_twice->v_names, rebuilt->v_names);

    // same results
    CLEC original(clec);
    ASSERT_EQ(original.link(global_ws_var, global_ws_scl), 0);
    ASSERT_EQ(rebuilt->link(global_ws_var, global_ws_scl), 0);
    int nb_periods = global_ws_var->get_sample()->nb_periods;
    for(int t = 0; t < nb_periods; t++)
    {
        double expected_value = original.execute(t);
        double value = rebuilt->execute(t);
        if(IODE_IS_A_NUMBER(expected_value))
            EXPECT_DOUBLE_EQ(value, expected_value) << "t = " << t;
        else
            EXPECT_FALSE(IODE_IS_A_NUMBER(value)) << "t = " << t;
    }
}

TEST_F(LecTest, CLEC_BinaryToClec)
{
    // A = 0 1 2 ... 20, B = 0 2 4 ... 40 (sample 2000Y1:2020Y1)
    create_dummy_lists_and_vars();
    global_ws_scl->add("c1", Scalar(0.5));
    global_ws_scl->add("c2", Scalar(-1.5));
    global_ws_scl->add("c3", Scalar(0.25));

    std::vector<std::string> lecs =
    {
        // operators, constants (double constants exactly representable as float), lags
        "A + 2.5 * B[-1] - 3 / (A + 1)",
        // functions, nested parentheses
        "ln(A + 1) + exp(B / 40, 0.5) + max(A, (B - 1) * 2, 3)",
        // periods, timed variables, values
        "A[2002Y1] + B[2005Y1][-1] + t + pi + if(t = 2003Y1, 1, 0)",
        // coefficients
        "c1 + c2 * A + c3 * B[-2] + c1 * c3",
        // time functions (LEC_TFN), nested
        "sum(2001Y1, 2005Y1, A + B) + mean(t - 2, t, ln(A + 1)) + d(A) + l(2, B)",
        "sum(2001Y1, 2010Y1, mavg(2, B) + d(A[-1]))",
        // multi-time functions (LEC_MTFN), nested in and containing time functions
        "covar0(2000Y1, 2010Y1, A, B + 1)",
        "corr(A, B) + sum(2005Y1, 2010Y1, covar(A, B)) + covar0(2000Y1, 2010Y1, d(A), l(1, B))",
        "covar(2000Y1, 2020Y1, corr(A, B + 1) * A, B)"
    };
    for(const std::string& lec : lecs)
    {
        SCOPED_TRACE("LEC: " + lec);
        check_binary_to_clec(CLEC(lec));
    }

    // equations
    std::vector<std::pair<std::string, std::string>> eqs =
    {
        { "ln A := c1 + c2 * ln B + c3 * A[-1]", "A" },
        { "d(A) := c1 * d(B) + c2 * (A[-1] - c3 * B[-1])", "A" },
        // duplicated endogenous variable (LHS - RHS)
        { "A + c1 := c2 * A + B", "A" }
    };
    for(const auto& [eq, endo] : eqs)
    {
        SCOPED_TRACE("Equation: " + eq);
        CLEC clec(eq, endo);
        check_binary_to_clec(clec);
    }

    // a CLEC already linked (the attribute ref of the variables is saved)
    CLEC linked("A[-1] + B[2002Y1]");
    ASSERT_EQ(linked.link(global_ws_var, global_ws_scl), 0);
    check_binary_to_clec(linked);

    // double constants are saved as float, as rounded by the LEC compiler: same value
    CLEC clec_real("0.1 + A");
    ASSERT_TRUE(std::holds_alternative<LEC_CONST_REAL>(clec_real.v_expression[0]));
    EXPECT_EQ(std::get<LEC_CONST_REAL>(clec_real.v_expression[0]).get_value(), (double) 0.1f);
    std::vector<char> bytes = clec_to_bytes(clec_real);
    std::shared_ptr<CLEC> rebuilt = binary_to_clec(bytes.data());
    ASSERT_TRUE(std::holds_alternative<LEC_CONST_REAL>(rebuilt->v_expression[0]));
    EXPECT_EQ(std::get<LEC_CONST_REAL>(rebuilt->v_expression[0]).get_value(), (double) 0.1f);

    // name not used by the expression (endogenous variable of an inverted equation)
    CLEC clec_inv("ln A := c1 + B", "A");
    EXPECT_EQ(clec_inv.v_var_names, std::vector<std::string>({"A", "B"}));
    std::vector<char> bytes_inv = clec_to_bytes(clec_inv);
    std::shared_ptr<CLEC> rebuilt_inv = binary_to_clec(bytes_inv.data());
    EXPECT_EQ(rebuilt_inv->v_var_names, clec_inv.v_var_names);
    EXPECT_EQ(rebuilt_inv->v_coeff_names, clec_inv.v_coeff_names);

    // number of bytes available
    EXPECT_NO_THROW(binary_to_clec(bytes.data(), (long) bytes.size()));
    EXPECT_NO_THROW(binary_to_clec(bytes.data(), (long) bytes.size() + 10));
    EXPECT_THROW(binary_to_clec(bytes.data(), (long) bytes.size() - 1), std::runtime_error);
    EXPECT_THROW(binary_to_clec(bytes.data(), 0), std::runtime_error);

    // errors
    EXPECT_THROW(binary_to_clec(nullptr), std::invalid_argument);

    // inconsistent total length
    bytes = clec_to_bytes(CLEC("A + B"));
    std::vector<char> wrong = bytes;
    long tot_lg = (long) wrong.size() + 1;
    memcpy(wrong.data() + offsetof(CLEC_6_68, tot_lg), &tot_lg, sizeof(long));
    EXPECT_THROW(binary_to_clec(wrong.data()), std::runtime_error);

    // unknown type of element
    // NOTE: the executable expression is at the end: "A + B" -> [L_VAR A | L_VAR B | L_PLUS]
    wrong = bytes;
    wrong.back() = (char) 255;
    EXPECT_THROW(binary_to_clec(wrong.data()), std::runtime_error);

    // position of a name out of range
    wrong = bytes;
    long exec_lg;
    memcpy(&exec_lg, wrong.data() + offsetof(CLEC_6_68, exec_lg), sizeof(long));
    char* exec = wrong.data() + wrong.size() - exec_lg;
    short name_pos = 2;
    memcpy(exec + 1, &name_pos, sizeof(short));
    EXPECT_THROW(binary_to_clec(wrong.data()), std::runtime_error);

    // multi-time function without the length of each argument (format written by IODE 7.0.11)
    bytes = clec_to_bytes(CLEC("corr(A, B)"));
    memcpy(&exec_lg, bytes.data() + offsetof(CLEC_6_68, exec_lg), sizeof(long));
    exec = bytes.data() + bytes.size() - exec_lg;
    // [L_CORR | nb_args | nvargs | total length | length A | L_VAR A | length B | L_VAR B]
    short len_A;
    memcpy(&len_A, exec + 5, sizeof(short));
    EXPECT_EQ(len_A, (short) (1 + CVAR::BINARY_LENGTH));
    std::vector<char> no_lengths(exec, exec + 5);
    no_lengths.insert(no_lengths.end(), exec + 7, exec + 7 + len_A);
    no_lengths.insert(no_lengths.end(), exec + 9 + len_A, exec + exec_lg);
    long new_exec_lg = (long) no_lengths.size();
    long new_tot_lg = (long) (bytes.size() - exec_lg + new_exec_lg);
    wrong.assign(bytes.begin(), bytes.end() - exec_lg);
    wrong.insert(wrong.end(), no_lengths.begin(), no_lengths.end());
    memcpy(wrong.data() + offsetof(CLEC_6_68, tot_lg), &new_tot_lg, sizeof(long));
    memcpy(wrong.data() + offsetof(CLEC_6_68, exec_lg), &new_exec_lg, sizeof(long));
    EXPECT_THROW(binary_to_clec(wrong.data()), std::runtime_error);

    // read_saved_clec(): compiled form saved in binary files of equations and identities
    std::string lec = "A + c1 * B[-1]";
    bytes = clec_to_bytes(CLEC(lec));
    std::shared_ptr<CLEC> saved = read_saved_clec(bytes.data(), (long) bytes.size(), lec);
    ASSERT_TRUE(saved != nullptr);
#if DEBUG
    EXPECT_EQ(saved->lec, lec);
#endif
    EXPECT_EQ(*saved, *binary_to_clec(bytes.data()));
    // expressions without any name: shorter than sizeof(CLEC_6_68), which includes one LNAME
    for(const std::string& lec_no_name : { "1", "1 + 2 * 3.5" })
    {
        SCOPED_TRACE("LEC: " + lec_no_name);
        CLEC clec_no_name(lec_no_name);
        std::vector<char> bytes_no_name = clec_to_bytes(clec_no_name);
        EXPECT_LT(bytes_no_name.size(), sizeof(CLEC_6_68));
        saved = read_saved_clec(bytes_no_name.data(), (long) bytes_no_name.size(), lec_no_name);
        ASSERT_TRUE(saved != nullptr);
        EXPECT_TRUE(saved->v_names.empty());
        EXPECT_EQ(saved->v_expression.size(), clec_no_name.v_expression.size());
    }
    // empty element (IODE 7.0.6 to 7.0.10)
    EXPECT_TRUE(read_saved_clec(nullptr, 0, lec) == nullptr);
    EXPECT_TRUE(read_saved_clec(bytes.data(), 0, lec) == nullptr);
    // inconsistent
    EXPECT_TRUE(read_saved_clec(bytes.data(), (long) bytes.size() - 1, lec) == nullptr);
    EXPECT_TRUE(read_saved_clec(wrong.data(), (long) wrong.size(), "corr(A, B)") == nullptr);
    // multi-time function: never read (IODE 7.0.11 saved a broken form), even if valid
    bytes = clec_to_bytes(CLEC("corr(A, B)"));
    EXPECT_NO_THROW(binary_to_clec(bytes.data(), (long) bytes.size()));
    EXPECT_TRUE(read_saved_clec(bytes.data(), (long) bytes.size(), "corr(A, B)") == nullptr);
}

TEST_F(LecTest, CLEC_EquationConstructorWithStringLiteral)
{
    // a string literal as endogenous name must call CLEC(eq, endo),
    // not CLEC(lec, side_of_eq) (const char* -> bool conversion)
    std::string eq = "ln A := c1 + c2 * ln B";
    std::string endo = "A";
    CLEC from_string(eq, endo);
    CLEC from_literal(eq, "A");
    EXPECT_EQ(from_literal, from_string);
    EXPECT_EQ(from_literal.v_names, from_string.v_names);

    std::shared_ptr<CLEC> from_make_shared = std::make_shared<CLEC>(eq, "A");
    EXPECT_EQ(*from_make_shared, from_string);

    // the side_of_eq constructor is still called with a bool
    CLEC lhs("ln A", true);
    EXPECT_EQ(lhs.v_var_names, std::vector<std::string>{"A"});

    // null endogenous name -> the equation cannot be inverted
    EXPECT_THROW(CLEC(eq, (const char*) nullptr), std::runtime_error);
}

TEST_F(LecTest, CLEC_CompilationErrorDoesNotAffectNextCompilation)
{
    CLEC reference("A + 1");
    EXPECT_TRUE(L_YY == nullptr);

    // invalid expressions leaving functions/operators on the stack of operators
    // and the parser stream open when the compilation fails
    // NOTE: "ln A := B" is an equation, not an expression
    std::vector<std::string> invalid_lecs = {"ln A := B", "ln (A + B", "A + * B", "max(A, B", "()", "(A), B"};
    for(const std::string& invalid_lec : invalid_lecs)
    {
        EXPECT_THROW(CLEC clec(invalid_lec), std::runtime_error) << "LEC: " << invalid_lec;
        // the parser stream has been closed
        EXPECT_TRUE(L_YY == nullptr) << "LEC: " << invalid_lec;

        // the next compilation is not affected by the failed one
        CLEC clec("A + 1");
        EXPECT_EQ(clec, reference) << "after LEC: " << invalid_lec;
        EXPECT_EQ(clec.v_expression.size(), reference.v_expression.size()) << "after LEC: " << invalid_lec;
    }
}

TEST_F(LecTest, CLEC_EqualityWithOptionalSample)
{
    CLEC first("A + 1");
    CLEC second("A + 1");

    EXPECT_EQ(first, second);

    first.smpl_ptr = std::make_shared<Sample>("2000Y1", "2001Y1");
    EXPECT_FALSE(first == second);
    EXPECT_FALSE(second == first);

    second.smpl_ptr = std::make_shared<Sample>("2000Y1", "2001Y1");
    EXPECT_EQ(first, second);

    second.smpl_ptr = std::make_shared<Sample>("2000Y1", "2002Y1");
    EXPECT_FALSE(first == second);
}

TEST_F(LecTest, LEC)
{
    int t = 2;
    double expected_value = 0.0;

    print_test_title("Tests LEC");

    // Create objects
    create_dummy_lists_and_vars();

    // A = 0 1 2 3 4  5  6  7  8  9 10
    // B = 0 2 4 6 8 10 12 14 16 18 20
    Variable A = global_ws_var->get("A");
    Variable B = global_ws_var->get("B");

    // Tests LEC
    
    // ---- test lag ----
    check_lec("A[2002Y1]",     t, A[2]);
    check_lec("A[2002Y1][-1]", t, A[2]);
    check_lec("A[-1]",         t, A[1]);
    check_lec("A[-1][2002Y1]", t, A[1]);
    
    // ---- test operators (LEC_OP) ----
    check_lec("A + B",  t, A[t] + B[t]);

    // ---- test no-time functions (LEC_FN) ----
    check_lec("ln A", t, log(A[t]));
    check_lec("ln B", t, log(B[t]));
    check_lec("ln A + ln B", t, log(A[t]) + log(B[t]));
    check_lec("ln (A + B)", t, log(A[t] + B[t]));
    check_lec("log(A)", t, log(A[t]));
    check_lec("log(A, 2)", t, log(A[t]) / log(2));
    check_lec("exp(A)", t, exp(A[t]));
    check_lec("exp(A, B)", t, pow(A[t], B[t]));
    check_lec("round(B / 3)", 5, round(B[5] / 3.0));
    check_lec("round(B / 3, 2)", 5, round(B[5] * 100.0 / 3.0) / 100.0);
    check_lec("if(t=2002Y1, A + B, A - B)", t, A[t] + B[t]);
    check_lec("if(t=2002Y1, A + B, A - B)", t-1, A[t-1] - B[t-1]);
    check_lec("div0(A, B)", t, A[t] / B[t]);
    check_lec("div0(A, B)", 0, 0.0);            // B[...] = 0.0
    check_lec("lstderr(1, 2, 3)", t, 1.0);
    
    // ---- test time functions (LEC_TFN) ----
    expected_value = 0.0;
    for(int k = 1; k < 11; k++)
        expected_value += A[k];
    check_lec("sum(2001Y1, 2010Y1, A)", t, expected_value);

    expected_value = 0.0;
    for(int k = 1; k <= t; k++)
        expected_value += A[k];
    check_lec("sum(2001Y1, A)", t, expected_value);

    expected_value = 0.0;
    for(int k = 0; k <= t; k++)
        expected_value += A[k];
    check_lec("sum(A)", t, expected_value);

    expected_value = 0.0;
    for(int k = 1; k < 11; k++)
        expected_value += A[k];
    for(int k = 2; k < 9; k++)
        expected_value += B[k];
    check_lec("sum(2001Y1, 2010Y1, A) + sum(2002Y1, 2008Y1, B)", t, expected_value);

    expected_value = (A[t] + A[t+1] + A[t+2]) / 3.0;
    check_lec("mean(t, t+2, A)", t, expected_value);

    expected_value = B[t] * (A[t] + A[t+1] + A[t+2]) / 3.0;
    check_lec("B * mean(t, t+2, A)", t, expected_value);

    expected_value = A[t] / A[t-1];
    check_lec("r(A)", t, expected_value);
    
    expected_value = B[t] / B[t-1];
    check_lec("r(B)", t, expected_value);
    
    // ---- test variadic time functions (LEC_MTFN) ----
    // covar0([from [,to],] X, Y) = sum(Xi * Yi) / n 
    expected_value = 0.0;
    for(int k = 0; k < 11; k++)
        expected_value += A[k] * B[k];
    expected_value /= 11.0;
    check_lec("covar0(2000Y1, 2010Y1, A, B)", t, expected_value);

    double covar0_1 = expected_value;
    double covar0_2 = 0.0;
    for(int k = 2; k < 9; k++)
        covar0_2 += A[k] * B[k];
    covar0_2 /= 7.0;
    expected_value = covar0_1 + covar0_2;
    check_lec("covar0(2000Y1, 2010Y1, A, B) + covar0(2002Y1, 2008Y1, A, B)", t, expected_value);

    // ---- test macros (LEC_MACRO) ----
    std::string lst = global_ws_lst->get("LST1");
    EXPECT_EQ(lst, "A,B");
    lst = global_ws_lst->get("LST2");
    EXPECT_EQ(lst, "A,B,A");

    double max_value = (A[t] > B[t]) ? A[t] : B[t];
    check_lec("1 + max($LST1)", t, 1.0 + max_value);
    check_lec("1 + max(60, $LST1)", t, 61.0);
    check_lec("1 + max($LST2)", t, 1.0 + max_value);
}

TEST_F(LecTest, ExecuteLEC)
{
    Variable var_A = global_ws_var->get("A");

    std::shared_ptr<Sample> sample = global_ws_var->get_sample();
    EXPECT_TRUE(sample.get() != nullptr);

    int t = 10;
    double value = execute_lec("A + 1", t);
    EXPECT_DOUBLE_EQ(var_A[t] + 1, value);

    std::string period = "2002Y1";
    value = execute_lec("A - 1", period);
    t = global_ws_var->get_sample()->get_period_position(period);
    EXPECT_DOUBLE_EQ(var_A[t] - 1, value);

    std::vector<double> values = execute_lec("1 + A - 1");
    EXPECT_EQ(var_A, values);
}

// Reads all the tokens of a LEC expression with LecParser::read_next_token().
// Each token is returned as "group:type[:name|value]".
static std::vector<std::string> read_lec_tokens(const std::string& lec, std::string* error = nullptr)
{
    std::vector<std::string> tokens;
    LecParser parser;
    L_errno = 0;
    if(parser.open_string((char*) lec.c_str()) != 0)
        return { "OPEN_ERROR" };

    for(int i = 0; i < 100; i++)
    {
        int group = 0;
        TOKEN token = parser.read_next_token(group);
        // NOTE: token.type is not set on a macro error
        std::string text = (group == L_MACRO_ERR) ? "macro error" : std::to_string(group) + ":" + std::to_string(token.type);
        if(group == L_VAR || group == L_COEF)
            text += ":" + std::string(token.name);
        else if(group == L_LCONST)
            text += ":" + std::to_string(token.long_value);
        else if(group == L_DCONST)
            text += ":" + std::to_string(token.real_value);
        else if(group == L_PERIOD)
            text += ":" + token.period.to_string();
        tokens.push_back(text);
        if(group == TOKEN_EOF || group == TOKEN_ERROR || group == L_MACRO_ERR || group == L_SYNTAX_ERR)
            break;
    }
    if(error)
        *error = L_error();
    parser.close();
    return tokens;
}

static std::string tok(int group, int type, const std::string& value = "")
{
    std::string text = std::to_string(group) + ":" + std::to_string(type);
    if(!value.empty())
        text += ":" + value;
    return text;
}

TEST_F(LecTest, ParserTokens)
{
    using V = std::vector<std::string>;
    const std::string eof = tok(TOKEN_EOF, TOKEN_EOF);

    // variables, coefficients (scalars), lags, constants and periods
    EXPECT_EQ(read_lec_tokens("ln A[-1] + c1 * 1.5"), (V{
        tok(L_FN, L_LN), tok(L_VAR, L_VAR, "A"), tok(L_OPENB, L_OPENB), tok(L_OP, L_MINUS),
        tok(L_LCONST, L_LCONST, "1"), tok(L_CLOSEB, L_CLOSEB), tok(L_OP, L_PLUS),
        tok(L_COEF, L_COEF, "c1"), tok(L_OP, L_TIMES), tok(L_DCONST, L_DCONST, std::to_string(1.5f)), eof }));
    EXPECT_EQ(read_lec_tokens("A[2000Q1] + 90Y1"), (V{
        tok(L_VAR, L_VAR, "A"), tok(L_OPENB, L_OPENB), tok(L_PERIOD, L_PERIOD, "2000Q1"),
        tok(L_CLOSEB, L_CLOSEB), tok(L_OP, L_PLUS), tok(L_PERIOD, L_PERIOD, "1990Y1"), eof }));

    // the keywords are case sensitive: LN is a variable name
    EXPECT_EQ(read_lec_tokens("LN"), (V{ tok(L_VAR, L_VAR, "LN"), eof }));

    // invalid period
    std::string error;
    EXPECT_EQ(read_lec_tokens("A[2000M13]", &error), (V{
        tok(L_VAR, L_VAR, "A"), tok(L_OPENB, L_OPENB), tok(TOKEN_ERROR, TOKEN_ERROR) }));
    EXPECT_EQ(error, "(string)[10]:illegal period");
    // no open stream: no position in the error message
    EXPECT_EQ(L_error(), "illegal period");

    // macros ($LIST): the ';' are replaced by ','
    global_ws_lst->add("LSTAB", "A;B");
    EXPECT_EQ(read_lec_tokens("$LSTAB"), (V{
        tok(L_VAR, L_VAR, "A"), tok(L_COMMA, L_COMMA), tok(L_VAR, L_VAR, "B"), eof }));
    EXPECT_EQ(read_lec_tokens("$UNKNOWN_LIST", &error), (V{ "macro error" }));
    EXPECT_EQ(error, "(string)[13]:macro undefined");
    global_ws_lst->remove("LSTAB");

    // strings: expanded with K_expand(), the ';' are replaced by ','
    EXPECT_EQ(read_lec_tokens("'A;B'"), (V{
        tok(L_VAR, L_VAR, "A"), tok(L_COMMA, L_COMMA), tok(L_VAR, L_VAR, "B"), eof }));
    EXPECT_EQ(read_lec_tokens("'A"), (V{ tok(L_VAR, L_VAR, "A"), eof }));
}

TEST_F(LecTest, ParserStream)
{
    // the global stream L_YY is open between open_string() and close()
    LecParser parser;
    EXPECT_EQ(parser.open_string((char*) "A + B"), 0);
    EXPECT_TRUE(L_YY != nullptr);
    EXPECT_TRUE(L_YY->is_case_sensitive());
    parser.close();
    EXPECT_TRUE(L_YY == nullptr);

    // file not found
    EXPECT_EQ(parser.open_file((char*) (str_output_test_dir + "lec_not_found.txt").c_str()), -1);
    EXPECT_TRUE(L_YY == nullptr);

    // the LEC expression is read from a file
    std::string filepath = str_output_test_dir + "lec_file.txt";
    {
        std::ofstream out(filepath, std::ios::binary);
        out << "ln(A) + B";
    }
    EXPECT_EQ(parser.open_file((char*) filepath.c_str()), 0);
    int group;
    parser.read_next_token(group);
    EXPECT_EQ(group, L_FN);
    parser.close();

    // #include in a LEC string (the scr4 YY functions crashed): file not found -> syntax error
    EXPECT_THROW(CLEC clec("A + #include \"lec_not_found.txt\""), std::runtime_error);
    EXPECT_TRUE(L_YY == nullptr);
}

TEST_F(LecTest, FunctionsList)
{
    std::vector<std::string> functions = build_lec_functions_list();
    EXPECT_TRUE(std::is_sorted(functions.begin(), functions.end()));
    EXPECT_EQ(functions.front(), "abs");
    EXPECT_EQ(functions.back(), "vmin");
    EXPECT_TRUE(std::find(functions.begin(), functions.end(), "ln") != functions.end());
    // operators and 1-char functions are not listed
    EXPECT_TRUE(std::find(functions.begin(), functions.end(), "d") == functions.end());
}
