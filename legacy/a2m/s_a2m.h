/* The A2M script language was created and developed by Jean-Marc Paul. */
#pragma once

#include <scr4.h>

#ifdef PRWINDOWS
#include <scr4w.h>
#endif

#include <cpp/s_cpp.h>
#include <math.h>

#include <string>
#include <vector>
#include <array>
#include <span>
#include <variant>
#include <memory>
#include <optional>
#include <algorithm>
#include <cstdio>

/******** DEFINES **************/

#define A2M_DESTGDIPRT  1
#define A2M_DESTGDIEMF  2
#define A2M_DESTGDIWMF  3
#define A2M_DESTRTF     4
#define A2M_DESTHTML    5
#define A2M_DESTFRM     6
#define A2M_DESTA2M     7
#define A2M_DESTCSV     8
#define A2M_DESTDUMMY   9
#define A2M_DESTTCHRT  10

#define A2M_PAGE    1
#define A2M_PAR     2
#define A2M_TBL     3
#define A2M_GRF     4
#define A2M_LINE1   5
#define A2M_LINE2   6
#define A2M_TOPIC   7
#define A2M_TOPICKW 8
#define A2M_LINE    9
#define A2M_ETOPIC  10
#define A2M_TOPICALIAS 11
#define A2M_MINIDOC 12
#define A2M_GOTO    13
#define A2M_MARGINS 14

#define A2M_TEXT    0
#define A2M_IMAGE   1
#define A2M_NEWLINE 2
#define A2M_TAB     3
#define A2M_SEP     4
#define A2M_IMAGEF  5
#define A2M_IMAGER  6
#define A2M_IMAGEFR 11
#define A2M_BHREF   12  /* JMP 29-04-99 */
#define A2M_EHREF   13  /* JMP 29-04-99 */
#define A2M_ANCHOR  14
#define A2M_FNOTE   15

/********* short cuts **********/

#define GR_X_scale (A2MGRFSCALE[0])
#define GR_Y_scale (A2MGRFSCALE[1])
#define GR_Z_scale (A2MGRFSCALE[2])

#define GR_X_origin (A2MGRFORIG[0])
#define GR_Y_origin (A2MGRFORIG[1])
#define GR_Z_origin (A2MGRFORIG[2])

#define GR_X_0      (A2MGRF0[0])
#define GR_Y_0      (A2MGRF0[1])
#define GR_Z_0      (A2MGRF0[2])

#define GR_WIDTH    (A2MGRFDIM[0])
#define GR_HEIGHT   (A2MGRFDIM[1])

#define GR_obj_id   A2MGRFOBJID
#define GR_graph_id A2MGRFID

/* defines */
#define A2MPCM  28.3
#define GR_WHITE        -2
#define GR_BLACK        -1

/****** STRUCTURES ************/

/**
 *  @brief Font definition of a paragraph or of a substring.
 */
struct A2MFNT 
{
    short   af_size;
    short   af_asize;       /* Added point size */
    short   af_color;
    short   af_pos;         /* -1=subscript, 0=normal, 1=superscript */
    U_ch    af_family;      /* 0='T'=Times, 'A'rial, 'C'ourier */
    U_ch    af_italic   :2;
    U_ch    af_bold     :2;
    U_ch    af_underline:2;
    U_ch    af_caps     :2;
    U_ch    af_strike   :2;

    int set_props(const std::string& ctag);
};

/**
 *  @brief Paragraph properties (one per paragraph tag in the catalog A2MPPRCAT).
 */
struct A2MPPR 
{
    std::string pp_tag;         /* Par tag (max 31 chars) */
    A2MFNT  pp_fnt = {};
    short   pp_just = 0;        /* 0=left, 1=center, 2=right, 3=dec, 4=leftright */
    short   pp_lmarg = 0;       /* left margin */
    short   pp_spaceb = 0;      /* space before */
    short   pp_spacea = 0;      /* space after */
    U_ch    pp_keepwn = 0;      /* keep with next */
    U_ch    pp_keepwp = 0;      /* keep with prev */
    U_ch    pp_number = 0;      /* numbering level */
    U_ch    pp_newpage = 0;     /* start top of page */
    U_ch    pp_bullet = 0;      /* bulleted */
    U_ch    pp_html = 0;        /* HTML Header level */
    U_ch    pp_nowrap = 0;      /* HTML NOWRAP */
};

/**
 *  @brief Catalog of the paragraph tags (see the A2M command .pardef).
 *         Owned by the A2MFILE that reads its definitions, shared with the paragraphs read from it.
 */
struct A2MPPRCAT 
{
    std::vector<A2MPPR> pprs;

    int find(const std::string& partag) const;

    A2MPPR& create(const std::string& partag);

    A2MPPR get(const std::string& tag) const;

    void clear() 
    { 
        pprs.clear(); 
    }

    int size() const 
    { 
        return (int) pprs.size(); 
    }

    A2MPPR& operator[](int i) 
    { 
        return pprs[i]; 
    }

    const A2MPPR& operator[](int i) const 
    { 
        return pprs[i]; 
    }
};

/**
 *  @brief Substring of a paragraph (item of an A2MSTRLIST).
 */
struct A2MSTR 
{
    std::string as_txt;     /* Paragraph text or filename (empty for A2M_NEWLINE, A2M_TAB, A2M_SEP...) */
    std::string as_ctag;    /* Character Tag, if any */
    A2MFNT  as_fnt = {};    /* Font properties */
    U_ch    as_type = 0;    /* A2M_TEXT, A2M_IMAGE, A2M_NEWLINE, A2M_TAB, A2M_SEP, ...*/
    long    as_w = 0, as_h = 0; /* Width and Height of the string */
};

/**
 *  @brief List of the substrings of a paragraph.
 */
struct A2MSTRLIST
{
    std::vector<A2MSTR> strs;
    /// true once a line (even an empty one) or a substring has been added: in the C version,
    /// ap_strs was then non-null (A2mAddParLine() always allocated the NULL-terminated array)
    bool    has_lines = false;

    int size() const
    {
        return (int)strs.size();
    }

    /// true if the list has no substring (the line(s) added, if any, were empty)
    bool empty() const
    {
        return strs.empty();
    }

    /// true if no line has ever been added (ap_strs == NULL in the C version)
    bool no_line() const
    {
        return !has_lines;
    }

    void clear()
    {
        strs.clear();
        has_lines = false;
    }

    A2MSTR& operator[](int i)
    {
        return strs[i];
    }

    const A2MSTR& operator[](int i) const
    {
        return strs[i];
    }

    /// Appends a substring of type `type`, with the attributes (font, tag...) of `proto` and an empty text
    A2MSTR& add(int type = 0, const A2MSTR& proto = {})
    {
        A2MSTR& as = strs.emplace_back(proto);
        has_lines = true;
        as.as_type = type;
        as.as_txt.clear();
        return as;
    }

    A2MSTR last_proto();

    void add_line(const std::string& line, int escch, const std::string& imgpath);

    void add_newline();

    void split(const std::string& txt, const A2MFNT& fnt);
};

/**
 *  @brief Paragraph.
 */
struct A2MPAR 
{
    A2MSTRLIST ap_strs;     /* Paragraph sub strings */
    A2MPPR  ap_ppr = {};    /* Paragraph props */
    A2MSTRLIST ap_as2;      /* Para Splitted in words */
    std::string ap_tag;     /* Paragraph tag  */
    std::shared_ptr<A2MPPRCAT> ap_pprs; /* Catalog of the paragraph tags (null = default props) */
    U_ch    ap_lfon = 0;    /* Linefeed ON */
    short   ap_lmarg = 0;   /* Left margin */
    short   ap_spaceb = 0;  /* Space before */
    short   ap_spacea = 0;  /* Space after */
    short   ap_w = 0;       /* Para width */
    short   ap_wmin = 0;    /* Min Para width (SEP's) */
    short   ap_wmax = 0;    /* Max Para width (NEWLINEs) */
    short   ap_h = 0;       /* Para height */
    short   ap_h1 = 0;      /* First line height */

    A2MPAR(const std::shared_ptr<A2MPPRCAT>& pprs, const std::string& tag = "");
    
    A2MPAR(const std::shared_ptr<A2MPPRCAT>& pprs, const std::string& tag, const std::string& txt);
    
    A2MPAR(const A2MPAR&) = delete;
    
    A2MPAR& operator=(const A2MPAR&) = delete;
    
    ~A2MPAR();

    void set_tag(const std::string& tag);
    
    void add_line(const std::string& txt);
    
    void add_newline();
    
    A2MPPR get_ppr() const;
    
    void set_ppr();
    
    int set_font(A2MFNT& fnt) const;
    
    int set_font(const A2MSTR& as, A2MFNT& fnt) const;
    
    int split_strs();
    
    int is_empty();

    /// Text of the first substring, or nullptr if the paragraph has no substring or if that text is empty
    const char* first_text() const
    {
        if(ap_strs.empty() || ap_strs[0].as_txt.empty()) return nullptr;
        return ap_strs[0].as_txt.c_str();
    }
};

/**
 *  @brief Table cell.
 */
struct A2MTC 
{
    std::unique_ptr<A2MPAR> atc_par;
    short   atc_ncells = 0,
            atc_center = 0; /* L=0, C=1, R=2, D=3, J=4, <tag>=5 */
    short   atc_w = 0;
};

/**
 *  @brief Table line.
 */
struct A2MTL 
{
    std::vector<A2MTC> atl_tcs;    /* cells (empty if atl_type != 0) */
    short   atl_type = 0;
    short   atl_hbf = 0; /* 0=Header, 1=Boodi, 2=Fouter */
    short   atl_h = 0;
};

/**
 *  @brief Table.
 */
struct A2MTBL 
{
    std::string at_tag;             /* Table tag, if defined (empty if not) */
    std::unique_ptr<A2MPAR> at_title;       /* Title */
    std::unique_ptr<A2MPAR> at_footnote;    /* Footnote */
    std::vector<A2MTL> at_tls;      /* Body lines */
    short   at_nc = 0;
    std::vector<double> at_widths;  /* User defined col widths (cm), empty if not defined */
    std::vector<short> at_ws;       /* Col widths  */
    short   at_spaceb = 0;          /* Space before */
    short   at_spacea = 0;          /* Space after */
    short   at_h = 0;               /* Table height */
    short   at_h1 = 0;              /* First block height */
    short   at_hhead = 0;           /* Header height */
    short   at_hfoot = 0;           /* Footer height */
    short   at_hbody = 0;           /* Body   height */
    short   at_hbody1 = 0;          /* First body line height */
    short   at_shadcol[2] = {};     /* Shading colors*/
    short   at_shadbrush[2] = {};   /* Shading brushs*/
    short   at_border = 0;          /* Border Width*/
    short   at_break = 0;           /* Break */           /* JMP 08-09-97 */
    short   at_newpage = 0;         /* New Page */        /* JMP 08-09-97 */
    short   at_tspaceb = 0;         /* Space before .tspaceb */     /* JMP 15-03-2004 */
    short   at_tspacea = 0;         /* Space after .tspacea */      /* JMP 15-03-2004 */

    A2MTBL();
    
    A2MTBL(const A2MTBL&) = delete;
    
    A2MTBL& operator=(const A2MTBL&) = delete;
    
    ~A2MTBL();

    int add_line(int type, int pos);
    
    int set_nc(int nc);
    
    int end();
};

struct A2MPEN 
{
    double  p_width;                /* valeur en pts */
    char    p_color[9];
    short   p_nbsegments;
    double  p_segment[8];           /* valeur en pts */
};

struct A2MBRUSH 
{
    short   b_fill;
    char    b_color[9];
};

/**
 *  @brief Graph grid (item of A2MGRF::ag_grids).
 */
struct A2MGRID
{
    double  ag_val = 0;
    short   ag_type = 0;
};

/**
 *  @brief Graph label (item of A2MGRF::ag_labs).
 */
struct A2MLAB
{
    std::unique_ptr<A2MPAR> al_par;
    double  al_val = 0;
};

/**
 *  @brief Graph series (item of A2MGRF::ag_gxy).
 */
struct A2MGXY
{
    std::unique_ptr<A2MPAR> xy_title;
    std::vector<double> xy_vals;    /* pairs (x, y) */
    short   xy_type = 0;   /* 0 = L ; 1 = B ; 2 = S ; 3 = F */
    short   xy_axis = 0;   /* 0 = y ; 1 = z */

    /// number of observations (pairs (x, y) in xy_vals)
    int nobs() const
    {
        return (int)(xy_vals.size() / 2);
    }
};

/**
 *  @brief Graph. The drawing methods (print(), draw()...) send the graph to the current device
 *         (see A2MGRFDEV and A2M_GRF_DEV).
 */
struct A2MGRF 
{
    std::unique_ptr<A2MPAR> ag_title;
    std::unique_ptr<A2MPAR> ag_footnote;
    std::unique_ptr<A2MPAR> ag_header;
    std::unique_ptr<A2MPAR> ag_footer;
    std::unique_ptr<A2MPAR> ag_legends[3];  /* Axes titles x, y, z */
    std::shared_ptr<A2MPPRCAT> ag_pprs;     /* Catalog of the paragraph tags (for the grid labels) */

    double  ag_size[2] = {};        /* Graph size in cm */
    double  ag_mins[3] = {};
    double  ag_maxs[3] = {};

    std::array<short, 3> ag_grid = {};        /* N = none, M = Major, m = Minor , T, t = time */
    std::vector<A2MGRID> ag_grids[3];
    std::vector<A2MLAB>  ag_labs[3];

    std::vector<A2MGXY>  ag_gxy;
    short   ag_spaceb = 0;
    short   ag_spacea = 0;
    short   ag_h = 0;
    short   ag_w = 0;
    short   ag_newpage = 0;   /* JMP 08-09-97 */
    short   ag_fillbrush = 0; /* JMP 20-02-98 */
    short   ag_fillcolor = 0; /* JMP 20-02-98 */
    short   ag_box = 0;       /* JMP 20-02-98 */

    A2MGRF();
    
    A2MGRF(const A2MGRF&) = delete;
    
    A2MGRF& operator=(const A2MGRF&) = delete;
    
    ~A2MGRF();

    int print();
    
    int init();
    
    int end();
    
    int draw();
    
    int draw_title();
    
    int draw_legend();
    
    int bar_nbr();
    
    int draw_grid();
    
    int draw_xy();
    
    int plot();
    
    int plot_grid(const std::array<double, 3>& left, const std::array<double, 3>& right, const std::array<double, 3>& incr, const std::array<int, 3>& nbdec);
    
    int grid_line(int type, double left, double right, double span, A2MPAR *text, int dir, double maxi, int level);
    
    int calc_mins(std::array<double, 3>& mins, std::array<double, 3>& maxs);
    
    int calc_incr(short grid, double mini, double maxi, double& incr, int& nbdec, double& left, double& right, double& lbar);
};

/**
 *  @brief Topic (help file generation).
 */
struct A2MTOP 
{
    short   atp_nb = 0;
    short   atp_level = 0;
    short   atp_linkauto = 0;
    short   atp_linkcase = 0;
    short   atp_linkpart = 0;
    short   atp_lg = 0;
    short   atp_linktitle = 0;
    std::string atp_keyws;
    std::string atp_keywsu;    /* atp_keyws in uppercase */

    A2MTOP();
    
    A2MTOP(const A2MTOP&) = delete;
    
    A2MTOP& operator=(const A2MTOP&) = delete;
    
    ~A2MTOP();
};

struct A2MTKW 
{
    std::string atk_keyws;
};

struct A2MLINE 
{
    short   al_type = 0;
};

struct A2MPAGE 
{
    short   apg_type = 0;
};

struct A2MGOTO 
{
    double ag_x = 0;
    double ag_y = 0;
};

struct A2MMARGINS 
{
    double am_left = 0, am_right = 0;
    double am_top = 0, am_bottom = 0;
};

/**
 *  @brief Content of an A2MOBJ: the structure (owned by the object) of the paragraph, table, graph...
 *         or std::monostate if the object has no content.
 */
using A2MCONTENT = std::variant<std::monostate,
                                std::unique_ptr<A2MPAR>,        /* A2M_PAR */
                                std::unique_ptr<A2MTBL>,        /* A2M_TBL */
                                std::unique_ptr<A2MGRF>,        /* A2M_GRF */
                                std::unique_ptr<A2MTOP>,        /* A2M_TOPIC, A2M_TOPICALIAS */
                                std::unique_ptr<A2MPAGE>,       /* A2M_PAGE */
                                std::unique_ptr<A2MLINE>,       /* A2M_LINE */
                                std::unique_ptr<A2MGOTO>,       /* A2M_GOTO */
                                std::unique_ptr<A2MMARGINS>>;   /* A2M_MARGINS */

/**
 *  @brief A2M object: a paragraph, a table, a graph, a topic... (see A2M_PAR, A2M_TBL...).
 *         The object owns its content ao_ptr (see A2MCONTENT).
 */
struct A2MOBJ
{
    short   ao_type = 0;
    A2MCONTENT ao_ptr;
    short   ao_spaceb = 0;
    short   ao_spacea = 0;
    short   ao_w = 0;
    short   ao_h = 0;
    short   ao_h1 = 0;
    short   ao_kwn = 0;
    short   ao_newpage = 0;   /* JMP 08-09-97 */

    A2MOBJ(int type, const std::shared_ptr<A2MPPRCAT>& pprs = nullptr);

    A2MOBJ(const A2MOBJ&) = delete;

    A2MOBJ& operator=(const A2MOBJ&) = delete;

    A2MOBJ(A2MOBJ&&) = default;

    A2MOBJ& operator=(A2MOBJ&&) = default;

    ~A2MOBJ() = default;

    /// Content of the object if it is a T (A2MPAR, A2MTBL...), null otherwise
    template<class T> T *get() const
    {
        const std::unique_ptr<T> *p = std::get_if<std::unique_ptr<T>>(&ao_ptr);
        return p ? p->get() : nullptr;
    }
};

struct A2MANCHOR 
{
    std::string aa_name;
    std::vector<A2MOBJ> aa_aos;
};

/* Deleters of the files of A2MFILE */
struct A2MCPPCLOSE
{
    void operator()(CPPFILE *cpp) const { CppClose(cpp); }
};

struct A2MFCLOSE
{
    void operator()(FILE *fd) const { fclose(fd); }
};

/**
 *  @brief A2M file (type 0) or memory stream (type 2) being read.
 *         A memory stream sends the A2M text recorded by mem_record() to the destination started
 *         by mem_begin() and ended by mem_end().
 */
struct A2MFILE 
{
    std::unique_ptr<CPPFILE, A2MCPPCLOSE> af_cpp;   /* CPPFILE (closed by CppClose()) */
    std::shared_ptr<A2MPPRCAT> af_pprs = std::make_shared<A2MPPRCAT>(); /* Catalog of the paragraph tags */
    std::string af_outfile;         /* Output File */
    std::unique_ptr<FILE, A2MFCLOSE> af_fda2m;      /* File descriptor A2M (closed by fclose()) */
    short   af_dest = 0;            /* Destination */

    A2MFILE(const std::string& filename, int type);
    
    A2MFILE(const A2MFILE&) = delete;
    
    A2MFILE& operator=(const A2MFILE&) = delete;
    
    ~A2MFILE();

    /// true if the file (or memory stream) is open
    bool is_open() const
    {
        return af_cpp != nullptr;
    }

    // reading (s_a2mrd.cpp)
    std::string read_var();
    int read_int();
    int def_ch(int& escch);
    std::string def_par();
    std::unique_ptr<A2MOBJ> read_line(int type);
    std::unique_ptr<A2MOBJ> read_goto();
    std::unique_ptr<A2MOBJ> read_margins();
    std::unique_ptr<A2MOBJ> read_page();
    std::unique_ptr<A2MOBJ> read_topic();
    std::unique_ptr<A2MOBJ> read_topic_alias();
    void read_topic_keyws(A2MTOP& atp);
    int read_topic_link(A2MTOP& atp);
    int read_topics_link();
    int read_all_topics();
    std::unique_ptr<A2MOBJ> read_par();
    int read_tbl_line(A2MTBL& at, int pos);
    int read_tbl_width(A2MTBL& at);
    int read_par_line(std::unique_ptr<A2MPAR>& ap);
    std::unique_ptr<A2MOBJ> read_tbl();
    std::string read_gr_txt();
    double read_1dbl();
    int read_gr_grids(std::vector<A2MGRID>& grds);
    int read_gr_labs(std::vector<A2MLAB>& labs);
    int read_gr_grid(std::array<short, 3>& grid);
    int read_gr_xy(std::vector<A2MGXY>& gxys, int axis);
    int read_align();
    int read_gr_ty(std::vector<A2MGXY>& gxys, int axis);
    int read_gr_box(A2MGRF& ag);
    int skip_brackets();
    std::unique_ptr<A2MOBJ> read_graph();
    std::unique_ptr<A2MOBJ> read_cmd();
    int read_cmd_no_obj(const std::string& str);
    int read_tshading();
    std::unique_ptr<A2MOBJ> read_obj();
    int read_par_string(std::string& str);
    int read_par_val();
    int read_par_chars(const std::string& chars, int upper);
    int read_par_char();
    int read_par_alias(A2MPPR& pp);
    int read_par_def();
    int read_anchor(int save);
    std::string error_msg() const;
    int create_par_catalog();
    int print_error(const std::string& msg);

    // memory stream (s_a2mmem.cpp)
    int mem_begin(int dest, const std::string& outfile, int ask);
    int mem_end();
    int mem_record(const std::string& str);
    int mem_record_file(const std::string& filename);
    int mem_flush();
};

/****** GRAPH DEVICES ************/

/**
 *  @brief Functions of a graph device (MIF, GDI...) used by the A2MGRF drawing methods.
 *         A null function pointer means that the device does not implement the operation.
 *         The current device is A2M_GRF_DEV, set by the device before calling A2MGRF::print().
 */
struct A2MGRFDEV 
{
    int (*init)(A2MGRF& ag);
    int (*end)(A2MGRF& ag);
    int (*pen)(const A2MPEN& pen);
    int (*brush)(const A2MBRUSH& brush);
    int (*line)(int axis, double x1, double y1, double x2, double y2, int props);
    int (*text)(int axis, double x, double y, const std::string& string, const std::string& align, const std::string& color);
    int (*label)(int axis, double x, double y, char line, char bar, const std::string& title);
    int (*par)(int axis, double x, double y, A2MPAR& par, const std::string& align, const std::string& color);
    int (*group_obj)();
    int (*group)();
    int (*box)(int axis, double x, double y, double w, double h, int props);
    int (*poly_line)(int axis, std::span<const double> vals, int props);   // vals: x,y pairs
    int (*poly_bar)(int axis, std::span<const double> vals, double width, int props);
    int (*prepare)();
    int (*get_pen)(int props, A2MPEN& pen);
    int (*get_brush)(int props, A2MBRUSH& brush);
};

/* current graph device (A2M_FR_GRF_DEV, A2M_GDI_GRF_DEV, defined at the end of this file) */
inline A2MGRFDEV *A2M_GRF_DEV = 0;

/* Calls to the current graph device: return 0 if the device does not implement the operation */
inline int A2mDEVGrfInit(A2MGRF& ag)
    { return A2M_GRF_DEV->init ? A2M_GRF_DEV->init(ag) : 0; }

inline int A2mDEVGrfEnd(A2MGRF& ag)
    { return A2M_GRF_DEV->end ? A2M_GRF_DEV->end(ag) : 0; }

inline int A2mDEVGrfPen(const A2MPEN& pen)
    { return A2M_GRF_DEV->pen ? A2M_GRF_DEV->pen(pen) : 0; }

inline int A2mDEVGrfBrush(const A2MBRUSH& brush)
    { return A2M_GRF_DEV->brush ? A2M_GRF_DEV->brush(brush) : 0; }

inline int A2mDEVGrfLine(int axis, double x1, double y1, double x2, double y2, int props)
    { return A2M_GRF_DEV->line ? A2M_GRF_DEV->line(axis, x1, y1, x2, y2, props) : 0; }

inline int A2mDEVGrfText(int axis, double x, double y, const std::string& string, const std::string& align, const std::string& color)
    { return A2M_GRF_DEV->text ? A2M_GRF_DEV->text(axis, x, y, string, align, color) : 0; }

inline int A2mDEVGrfLabel(int axis, double x, double y, char line, char bar, const std::string& title)
    { return A2M_GRF_DEV->label ? A2M_GRF_DEV->label(axis, x, y, line, bar, title) : 0; }

inline int A2mDEVGrfPar(int axis, double x, double y, A2MPAR& par, const std::string& align, const std::string& color)
    { return A2M_GRF_DEV->par ? A2M_GRF_DEV->par(axis, x, y, par, align, color) : 0; }

inline int A2mDEVGrfGroupObj()
    { return A2M_GRF_DEV->group_obj ? A2M_GRF_DEV->group_obj() : 0; }

inline int A2mDEVGrfGroup()
    { return A2M_GRF_DEV->group ? A2M_GRF_DEV->group() : 0; }

inline int A2mDEVGrfBox(int axis, double x, double y, double w, double h, int props)
    { return A2M_GRF_DEV->box ? A2M_GRF_DEV->box(axis, x, y, w, h, props) : 0; }

inline int A2mDEVGrfPolyLine(int axis, std::span<const double> vals, int props)
    { return A2M_GRF_DEV->poly_line ? A2M_GRF_DEV->poly_line(axis, vals, props) : 0; }

inline int A2mDEVGrfPolyBar(int axis, std::span<const double> vals, double width, int props)
    { return A2M_GRF_DEV->poly_bar ? A2M_GRF_DEV->poly_bar(axis, vals, width, props) : 0; }

inline int A2mDEVGrfPrepare()
    { return A2M_GRF_DEV->prepare ? A2M_GRF_DEV->prepare() : 0; }

inline int A2mDEVGrfGetPen(int props, A2MPEN& pen)
    { return A2M_GRF_DEV->get_pen ? A2M_GRF_DEV->get_pen(props, pen) : 0; }

inline int A2mDEVGrfGetBrush(int props, A2MBRUSH& brush)
    { return A2M_GRF_DEV->get_brush ? A2M_GRF_DEV->get_brush(props, brush) : 0; }

/* C string (global variable) as a std::string: empty if null */
inline std::string A2mStr(const char *s) 
    { return s ? s : ""; }

inline std::string A2mStr(const U_ch *s) 
    { return s ? (const char *)s : ""; }



/************** VARIABLES ********************/
/* Public (Modifiables par programme) */
inline int A2M_TFONTSIZE = 8;
inline int A2M_FONTSIZE = 10;
inline int A2M_FONTINCR = 2;
inline int A2M_FONTFAMILY = 'H';
inline int A2M_TFONTFAMILY = 'H'; /* JMP 26-02-98 */
inline int A2M_TBREAK = 1;
inline int A2M_TPAGE = 0;
inline int A2M_GPAGE = 0; /* JMP 08-09-97 */
inline std::string A2M_CURTAG = "par_0";
/* page header and footer: none if not set; in RTF, an empty one clears the previous one */
inline std::optional<std::string> A2M_PGHEAD;
inline std::optional<std::string> A2M_PGFOOT;
inline int A2M_CMDCH = '.';
inline int A2M_ESCCH = '\\';
inline int A2M_SEPCH = '&';
inline int A2M_DEFCH = '&';
inline int A2M_TSHADING_COL[2] = {4, 4};
inline int A2M_TSHADING_BRUSH[2] = {7, 5};
inline int A2M_NUMBERS = 1;
inline int A2M_LFON = 0;
inline int A2M_BLON = 0;
inline std::vector<std::unique_ptr<A2MTOP>> A2M_TOPICS;  /* JMP 17-05-99 */
inline int A2M_TOPS_CASE = 1; /* JMP 21-05-99 */
inline int A2M_TOPS_AUTO = 1; /* JMP 21-05-99 */
inline int A2M_TOPS_PARTIAL = 0; /* JMP 21-05-99 */
inline int A2M_TOPS_TITLE = 0; /* JMP 24-05-99 */
inline int A2M_MAXPARLEVEL = 7;  /* JMP 03-09-11 */
inline int A2M_GR_MULTIBAR = 0;  /* JMP 21-11-2011 */

/* Public GDI specific */
inline int A2M_GDI_COLOR = 1;
inline int A2M_GDI_TBORDER = 2;
inline int A2M_GDI_LMARG = 12;
inline int A2M_GDI_RMARG = 12;
inline int A2M_GDI_TMARG = 12;
inline int A2M_GDI_BMARG = 12;
inline int A2M_GDI_TWIDTH_FIXED = 0; /* JMP 21-03-05  : Si 0 (dft), Ã©largi les colonnes au min du paragraphe, si 1, reste fixe*/

/* Public GIF specific */
inline int A2M_GIF_BGCOLOR[3] = {};
inline int A2M_GIF_TRCOLOR[3] = {};
inline int A2M_GIF_INTER = 0;
inline int A2M_GIF_TRANS = 0;
inline int A2M_GIF_WIDTH = 0;
inline int A2M_GIF_HEIGHT = 0;
inline int A2M_GIF_KEEP = 0;
inline int A2M_GIF_RESIZE = 0;
inline std::string A2M_GIF_FRAC;
inline int A2M_GIF_FONT = 0;
inline int A2M_GIF_FILLED = 0;

/* Public RTF specific */
inline int A2M_RTF_TCOLOR = 1;
inline int A2M_RTF_TBORDER = 1;
inline int A2M_RTF_TOC = 0;
inline std::string A2M_RTF_TITLE;          /* empty: no title */
inline std::string A2M_RTF_COPYRIGHT;      /* empty: no copyright */
inline int A2M_RTF_TCOL1 = 60; /* mm */
inline int A2M_RTF_TCOLN = 15; /* mm */
inline int A2M_RTF_TSPLIT = 1;
inline int A2M_RTF_TWIDTH = 165;
inline int A2M_RTF_HLINES = 0;
inline int A2M_RTF_VLINES = 0;
inline int A2M_RTF_COMPRESS = 1;
inline int A2M_RTF_GIFTOBMP = 0; /* JMP 16-12-97 */
inline int A2M_RTF_GIFTOPNG = 0; /* JMP 23-08-15 */
inline int A2M_RTF_OEMTOANSI = 1; /* JMP 12-04-07 */

/* Public MAKER specific */
inline int A2M_FRM_TCOLOR = 1;
inline int A2M_FRM_TCOL1 = 60; /* mm */
inline int A2M_FRM_TCOLN = 15; /* mm */
inline int A2M_FRM_TSPLIT = 1;
inline int A2M_FRM_TWIDTH = 165;
inline int A2M_FRM_TBORDER = 2;
inline int A2M_FRM_REF = 1;
inline int A2M_FRM_HLINES = 0;
inline int A2M_FRM_VLINES = 0;
inline int A2M_FRM_TTITLE= 1;

/* Public HTML specific */
inline int A2M_HTML_TCOLOR = 0;
inline int A2M_HTML_TBORDER = 1;
inline int A2M_HTML_TOC = 0;
inline std::optional<std::string> A2M_HTML_BODY;   /* not set: default colors, "" : plain <BODY > */
inline std::string A2M_HTML_TITLE;
inline int A2M_HTML_LTGT = 0;
inline int A2M_HTML_STRIP = 0;
inline int A2M_HTML_TTITLE= 1; /* JMP 12-02-99 */
inline int A2M_HTML_GIFTOBMP = 0; /* JMP 16-12-97 */
inline int A2M_HTML_GIFTOPNG = 0; /* JMP 23-08-15 */
inline std::string A2M_HTML_STYLE; /* JMP 09-05-99 */
inline std::string A2M_HTML_RELSTYLE; /* JMP 29-01-2004 */
inline std::string A2M_HTML_TARGET; /* JMP 28-02-2004 */
inline int A2M_HTML_AUTOLINK = 1; /* JMP 20-10-01 */
inline int A2M_HTML_IMGWIDTH = 0;    /* JMP 29-06-02 */
inline int A2M_HTML_IMGBORDER = -1;   /* JMP 29-06-02 */
inline int A2M_HTML_OEMTOANSI = 1; /* JMP 16-08-10 */
inline int A2M_HTML_NOINLINESTYLE = 0; /* JMP 25-09-10 */
/* HTML classes: not set: default class (A2mTable, A2mTR...), "": no class attribute */
inline std::optional<std::string> A2M_HTML_TABLECLASS; // JMP 4/10/2013
inline std::optional<std::string> A2M_HTML_TRCLASS; // JMP 4/10/2013
inline std::optional<std::string> A2M_HTML_THCLASS; // JMP 4/10/2013
inline std::optional<std::string> A2M_HTML_TDCLASS; // JMP 4/10/2013

/* Public CSV specific */
inline int A2M_CSV_SEP = ',';
inline int A2M_CSV_QUOTE = '"';
inline int A2M_CSV_NA = 1;

/* Private */
inline std::vector<A2MANCHOR> A2M_ANCHORS;
inline std::vector<std::string> A2M_FNOTES;

inline int A2M_TBLID = 0;
inline int A2M_FRAMEID = 0;
inline int A2MGRFID = 0;
inline int A2MGRFOBJID=1;
inline double A2MGRFDIM[3] = {};
inline double A2MGRF0[3] = {};
inline double A2MGRFSCALE[3] = {};
inline double A2MGRFORIG[3] = {};
/* MIF output files (closed by fclose()) */
inline std::unique_ptr<FILE, A2MFCLOSE> A2M_fdfrm;
inline std::unique_ptr<FILE, A2MFCLOSE> A2M_fdtbl;
inline std::unique_ptr<FILE, A2MFCLOSE> A2M_fdfrw;

/************ FUNCTIONS PROTOTYPES *******************/
/* s_a2mrd.cpp */
int A2mSupdbl(std::string& txt,int ljust);
int A2mReadTopics(const std::string& a2mfile);
int A2mFreeTopics(void);
int A2mReadA2mIni(const std::string& filename);
int A2mAnalysePeriod(const std::string& str,double& period,double& skip);
int A2mHHReplace1(std::string& res, const std::string& txt, const std::string& txtu, A2MTOP& atp);
std::string A2mHHTopic(const std::string& line);
int A2mFreeAnchors(void);
int A2mFindAnchor(const std::string& ref);
int A2mFreeFNotes(void);
int A2mAddFNote(const std::string& ref);

/* s_a2mseg.cpp */
int A2mCalcNumbering(int numb,std::string& txt);
int A2mFrCatFile(FILE *fdout,const std::string& outfile,const std::string& ext);

/* s_a2mhtm.cpp */
int A2mToHtml(const std::string& a2mfile,const std::string& outfile, int wh);
int A2mToHtmlStrip(const std::string& a2mfile, const std::string& outfile, int strp, int wh);
int A2mHtmlInit(const std::string& outfile,int wh);
int A2mHtmlEnd(void);
int A2mHtmlPrintObj(A2MOBJ& ao);
int A2mHtmlPrintObj(std::unique_ptr<A2MOBJ> ao);
int A2mHtmlCalcBlc(A2MPAR& ap);
int A2mHtmlOpenTab(int blc);
int A2mHtmlPrintPar(A2MPAR& ap,int tbl,int tcol);
int A2mHtmlFindTag(A2MPPR& pp,std::string& tag);
int A2mHtmlCalcTagFnt(const std::string& tag,A2MFNT& fnt);
int A2mHtmlPrintStr(A2MPAR& ap,int n,A2MFNT& fntt, int tbl);
int A2mHtmlResetFont(void);
int A2mHtmlPrintAttr(A2MPAR& ap,int n,A2MFNT& fntt);
int A2mHtmlPrintChar(FILE *fd, int ch);
int A2mHtmlPrintTbl(A2MTBL& at);
int A2mHtmlPrintGrf(A2MGRF& ag);
int A2mHtmlAFrame(const std::string& filename);
int A2mHtmlReadIni(const std::string& filename);
int A2mHtmlHhp(const std::string& outfile);
int A2mHtmlPrintFNotes(void);
int A2mHtmlPrintTopicCnt(A2MTOP& atp);
int A2mHtmlEndTopicCnt(void);
int A2mHtmlPrintTopic(A2MTOP& atp, int alias);
int A2mHtmlPrintTopicKey(A2MTOP& atp);
int A2mHtmlAnchor(const std::string& ref);
int A2mHtmlFNote(const std::string& ref);

/* s_a2mmsg.cpp */
void A2mMessage(const std::string& msg);
/* Public A2mMessage */
// Hook: if not null, replaces the default implementation of A2mMessage()
// (same convention as the *_super hooks of api/k_super.h)
inline void (*A2mMessage_super)(const std::string& msg) = nullptr;
void A2mMessage_toggle(int IsOn);

/* s_a2mcsv.cpp */
int A2mToCsv(const std::string& a2mfile,const std::string& outfile);
int A2mCsvInit(const std::string& outfile);
int A2mCsvEnd(void);
int A2mCsvPrintObj(std::unique_ptr<A2MOBJ> ao);
int A2mCsvPrintPar(A2MPAR& ap,int tbl,int tcol);
int A2mCsvPrintStr(A2MPAR& ap,int n);
int A2mCsvPrintChar(int ch);
int A2mCsvPrintTbl(A2MTBL& at);
int A2mCsvPrintGrf(A2MGRF& ag);
int A2mCsvAFrame(const std::string& filename);
int A2mCsvReadIni(const std::string& filename);

/* s_a2mrtf.cpp */
int A2mToRtf(const std::string& a2mfile,const std::string& outfile,int wh);
int A2mRtfInit(const std::string& outfile,int wh);
int A2mRtfEnd(const std::string& outfile, const A2MPPRCAT& pprs);
int A2mRtfPrintObj(std::unique_ptr<A2MOBJ> ao);
int A2mRtfHpj(const std::string& outfile);
int A2mRtfPrintTopic(A2MTOP& atp);
int A2mRtfPrintCntTxt(const std::string& txt);
int A2mRtfPrintTopicCnt(A2MTOP& atp);
int A2mRtfEndTopicCnt(void);
int A2mRtfPrintPar(A2MPAR& ap,int tbl);
int A2mRtfSetParProps(A2MPAR& ap,int tbl);
int A2mRtfPrintTxt(FILE *fd,const std::string& txt);
int A2mRtfPrintStr(A2MPAR& ap,int n);
int A2mRtfPrintStrImage(A2MPAR& ap,int n);
int A2mRtfPrintAttr(A2MPAR& ap,int n);
int A2mRtfPrintChar(FILE *fd,int ch);
int A2mRtfPrintTbl(A2MTBL& at);
int A2mRtfPrintTblLines(A2MTBL& at,int hbf);
int A2mRtfCellxs(A2MTBL& at,int line,int hbf,int hline);
int A2mRtfCalcFirstLine(A2MTBL& at,int hbf);
int A2mRtfCalcLastLine(A2MTBL& at,int hbf);
int A2mRtfPrintGrf(std::unique_ptr<A2MOBJ> ao);
int A2mRtfAFrame(const std::string& filename,int type);
int A2mRtfHeader(void);
int A2mRtfStyles(const A2MPPRCAT& pprs);
int A2mRtfReadIni(const std::string& filename);
void A2mRtfPrintPgHeadFoot(const std::string& txt, int type);
int A2mRtfPrintPage(A2MPAGE& ap, int tbl);

/* s_a2mfrm.cpp */
std::unique_ptr<FILE, A2MFCLOSE> A2mFrOpenFile(const std::string& outfile,const std::string& ext);
int A2mFrUnlinkFiles(const std::string& outfile);
int A2mToMif(const std::string& a2mfile,const std::string& outfile);
int A2mFrInit(const std::string& outfile);
int A2mFrPrintObj(std::unique_ptr<A2MOBJ> ao);
int A2mFrEnd(const std::string& outfile, const A2MPPRCAT& pprs);
int A2mFrPrintPar(A2MPAR& ap,int dest,int shift,int tbl,int grf,int just, const std::string& var);
int A2mFrPrintStr(FILE *fd,A2MPAR& ap,int n);
int A2mFrPrintChar(FILE *fd,int ch);
int A2mFrAFrame(FILE *fd,const std::string& filename,int type);
int A2mFrPrintAttr(FILE *fd,A2MPAR& ap,int n);
int A2mFrPrintTbl(A2MTBL& at);
int A2mFrCalcShading(int val);
std::string A2mFrRuling(int line);
int A2mFrPrintTblFmt(FILE *fd,A2MTBL& at);
int A2mFrPrintTblLines(A2MTBL& at,int hbf);
int A2mFrFontCatalog(void);
std::string A2mFrAlignment(int just);
std::string A2mFrNoYes(int ny);
std::string A2mFrPlacement(int newpage);
std::string A2mFrFontFamily(int family);
int A2mFrCatalogPar(const A2MPPRCAT& pprs);
int A2mFrCatalog1Par(FILE *fd,const A2MPPR& pp);
int A2mFrmReadIni(const std::string& filename);
int A2mFrPrintGrf(A2MGRF& agrf);
int A2mFrGrfInit(A2MGRF& ag);
int A2mFrGrfEnd(A2MGRF& ag);
int A2mFrGrfPen(const A2MPEN& pen);
int A2mFrGrfBrush(const A2MBRUSH& brush);
int A2mFrGrfLine(int axis,double x1,double y1,double x2,double y2,int props);
int A2mFrGrfText(int axis,double x,double y,const std::string& string,const std::string& align,const std::string& color);
int A2mFrGrfPar(int axis,double x,double y,A2MPAR& par,const std::string& align,const std::string& color);
int A2mFrGrfGroupObj(void);
int A2mFrGrfGroup(void);
int A2mFrGrfBox(int axis,double x,double y,double w,double h,int props);
int A2mFrGrfPolyLine(int axis,std::span<const double> vals,int props);
int A2mFrGrfPolyBar(int axis,std::span<const double> vals,double width,int props);
int A2mFrGrfPrepare(void);
int A2mFrGrfGetPen(int props,A2MPEN& pen);
int A2mFrGrfGetBrush(int props,A2MBRUSH& brush);

/* s_a2mgrf.cpp */
int A2mGrfBeginObj(void);
int A2mGrfEndObj(void);
int A2mGrfGroup(void);
int A2mGrfOrigin(const std::array<double, 3>& left,const std::array<double, 3>& right);
int A2mGrfTranslate(double x,double y,double z);
int A2mGrfBox(int axis,double x,double y,double w,double h,int props);
int A2mGrfLine(int axis,double x1,double y1,double x2,double y2,int props);
int A2mGrfPar(int axis,double x1,double y1,A2MPAR& par,const std::string& align,const std::string& color);
int A2mGrfPlotXy(int axis,int type,std::span<const double> vals,int props);
int A2mGrfPolyBar(int axis,std::span<const double> vals,double width,int props);
int A2mGrfLabel(int nbr,int type,A2MPAR& title,int props);
int A2mGrfPolyLine(int axis,std::span<const double> vals,int props);

#if defined(DOSWIN) || defined(SCRW32) || defined(WINDOWS)
/* s_a2mgdi.cpp */
int A2mGdiPrinterInit(HWND hWndOwner,int Dlg,const std::string& JobTitle);
void A2mGdiSetCatalog(const std::shared_ptr<A2MPPRCAT>& pprs);
int A2mGdiAllInit(void);
int A2mGdiPrinterEnd(void);
int A2mGdiAllEnd(void);
int A2mToGdiPrinter(HWND hWndOwner,int Dlg,const std::string& JobTitle,const std::string& a2mfile);
int A2mGdiPrintObj(std::unique_ptr<A2MOBJ> ao);
int A2mCalcObjSize(A2MOBJ& ao,int w);
int A2mGdiWriteObj(A2MOBJ& ao);
int A2mGdiPrepPar1(A2MPAR& ap);
int A2mGdiPrepPar2(A2MPAR& ap,int w);
int A2mPtsToPix(int pts);
int A2mGdiWritePar(A2MPAR& ap,int x,int y,int w,int just);
int A2mGdiCalcLineWH(A2MSTRLIST& as,int from,int& w,int& h);
int A2mGdiPrintLine(A2MSTRLIST& as,int from,int x,int y);
int A2mGdiCalcRect(A2MPAR& ap,int marg);
int A2mGdiCalcSubRect(A2MSTRLIST& as,int from,int to,long& w,long& h);
int A2mGdiSetFont(A2MFNT& fnt);
int A2mGdiCalcSizes(A2MPAR& ap);
int A2mGdiPrepTbl1(A2MTBL& at);
int A2mGdiPrepTblWs(A2MTBL& at,int w);
int A2mGdiPrepTbl2(A2MTBL& at);
int A2mGdiCalcTblH(A2MTBL& at);
int A2mGdiTblTitleH(A2MTBL& at);
int A2mGdiTblFootnoteH(A2MTBL& at);
int A2mGdiSubTblH(A2MTBL& at,int from,int nc,int hbf);
int A2mGdiCalcTblW(A2MTBL& at,int from,int nc);
int A2mWriteTblHBFwr(A2MTBL& at,int from,int nc,int hbf,int i,int wr);
int A2mWriteTblHBF(A2MTBL& at,int from,int nc,int hbf);
int A2mWriteTblCellwr(A2MTBL& at,int line,int from,int j,int nc,int& cx,int cy,int& ch,int wr);
int A2mGdiWriteSubTbl(A2MTBL& at,int from,int nc,int w);
int A2mGdiWriteTbl(A2MTBL& at);
int A2mFormFeed(void);
int A2mPageTitle(const std::string& txt,int yt,int yr,int just);
int A2mPageHead(void);
int A2mPageFoot(void);
int A2mGdiReadIni(const std::string& filename);
int A2mGdiPrepGrf(A2MGRF& ag);
int A2mGdiWriteGrf(A2MGRF& ag);
int A2mGdiTsf(double x1,double y1,int& gx1,int& gy1);
int A2mGdiGrfInit(A2MGRF& ag);
int A2mGdiGrfEnd(A2MGRF& ag);
int A2mGdiGrfLine(int axis,double x1,double y1,double x2,double y2,int props);
int A2mGdiGrfPar(int axis,double x,double y,A2MPAR& par,const std::string& align,const std::string& color);
int A2mGdiGrfGroupObj(void);
int A2mGdiGrfGroup(void);
int A2mGdiGrfBox(int axis,double x,double y,double w,double h,int props);
int A2mGdiGrfPolyLine(int axis,std::span<const double> vals,int props);
int A2mGdiGrfPolyBar(int axis,std::span<const double> vals,double width,int props);
int A2mGdiSetPen(int pen);
int A2mGdiGrfPrepare(void);

/* s_a2memf.cpp */
int A2mGdiEMFInit(const std::string& filename,int w,int h);
int A2mGdiEMFEnd(void);
int A2mGdiWMFEnd(void);
int A2mGdiWMFInit(const std::string& filename,int w,int h);
int A2mToGdiEMF(const std::string& a2mfile,const std::string& outfile,int w,int h);
int A2mGdiEMFGrf(const std::string& a2mfile,const std::string& outfile);

#endif /* DOSWIN ... */

/* s_a2mswf.cpp */
int A2mSWF_HTML(FILE* fd, int w, int h, A2MGRF& grf, int cnt);
int A2mSWFIni(void);

/* s_a2mgif.c (not part of legacy_a2m: A2mGIF_HTML() is a stub in s_a2mhtm.cpp) */
int A2mGIF_HTML(A2MGRF& go, const std::string& filename);

/* s_a2mmd.cpp */
int A2mToMD(const std::string& a2mfile, const std::string& outfile);
int A2mMDInit(const std::string& outfile);
std::string A2mReadFile(const std::string& filename);
int A2mMDEnd(const std::string& outfile);
int A2mMDPrintObj(A2MOBJ& ao);
int A2mMDPrintObj(std::unique_ptr<A2MOBJ> ao);
int A2mMDPrintTopic(A2MTOP& atp, int alias);
int A2mMDCalcBlc(A2MPAR& ap);
std::string A2mMDCalcResetAttr(void);
std::string A2mMDCalcAttr(A2MPAR& ap, int n, const A2MFNT& fntt);
int A2mMDPrintAttr(A2MPAR& ap, int n, A2MFNT& fntt);
std::string A2mMDCalcChar(int ch, int code);
std::string A2mMDAFrame(const std::string& filename);
std::string A2mMDFNote(const std::string& ref);
int A2mMDPrintFNotes(void);
std::string A2mMDCalcStr(A2MPAR& ap, int n, const std::optional<A2MFNT>& fntt, int tbl, int code);
std::string A2mMDCalcStrs(A2MPAR& ap, const std::optional<A2MFNT>& fnt, int tbl, int code);
std::string A2mMDCalcPar(A2MPAR& ap, int tbl, int tcol);
int A2mMDPrintPar(A2MPAR& ap, int tbl, int tcol);
int A2mMDFindTag(A2MPPR& pp, std::string& tag);
int A2mMDCalcTagFnt(const std::string& tag, A2MFNT& fnt);
int A2mMDGetCenter(A2MPAR& ap);
int A2mMDPrintTbl(A2MTBL& at);
int A2mMDPrintGrf(A2MGRF& ag);
int A2mMDAnchor(const std::string& ref);

/* s_a2mtch.cpp */
int A2mChrtInit(const std::string& outfile);
int A2mChrtPrintObj(std::unique_ptr<A2MOBJ> ao);
int A2mChrtEnd(int hdl);
int A2mChrtPrintGrf(int hdl, A2MGRF& grf);


/****** FILENAMES ************/

/**
 *  @brief Returns filename with the extension ext (as SCR_change_ext(), without length limit):
 *         the current extension, if any, is replaced; no extension if ext is empty.
 */
inline std::string A2mChangeExt(const std::string& filename, const std::string& ext)
{
    std::string res = filename;
    size_t  i = res.find_last_of(":!.\\/");
    if(i != std::string::npos && res[i] == '.') res.resize(i);
    if(!ext.empty()) res += "." + ext;
    return res;
}

/****** GRAPH DEVICES (tables) ************/

/* MIF (FrameMaker) graph device (functions in s_a2mfrm.cpp) */
inline A2MGRFDEV A2M_FR_GRF_DEV = {
    .init = A2mFrGrfInit,
    .end = A2mFrGrfEnd,
    .pen = A2mFrGrfPen,
    .brush = A2mFrGrfBrush,
    .line = A2mFrGrfLine,
    .text = A2mFrGrfText,
    .label = 0,
    .par = A2mFrGrfPar,
    .group_obj = A2mFrGrfGroupObj,
    .group = A2mFrGrfGroup,
    .box = A2mFrGrfBox,
    .poly_line = A2mFrGrfPolyLine,
    .poly_bar = A2mFrGrfPolyBar,
    .prepare = A2mFrGrfPrepare,
    .get_pen = A2mFrGrfGetPen,
    .get_brush = A2mFrGrfGetBrush
};

#if defined(DOSWIN) || defined(SCRW32) || defined(WINDOWS)
/* Windows GDI graph device (functions in s_a2mgdi.cpp) */
inline A2MGRFDEV A2M_GDI_GRF_DEV = {
    .init = A2mGdiGrfInit,
    .end = A2mGdiGrfEnd,
    .pen = 0,           /* A2mGdiGrfPen */
    .brush = 0,         /* A2mGdiGrfBrush */
    .line = A2mGdiGrfLine,
    .text = 0,          /* A2mGdiGrfText */
    .label = 0,
    .par = A2mGdiGrfPar,
    .group_obj = A2mGdiGrfGroupObj,
    .group = A2mGdiGrfGroup,
    .box = A2mGdiGrfBox,
    .poly_line = A2mGdiGrfPolyLine,
    .poly_bar = A2mGdiGrfPolyBar,
    .prepare = A2mGdiGrfPrepare,
    .get_pen = 0,       /* A2mGdiGrfGetPen */
    .get_brush = 0      /* A2mGdiGrfGetBrush */
};
#endif
