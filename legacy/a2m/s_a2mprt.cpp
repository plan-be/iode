/* The A2M script language was created and developed by Jean-Marc Paul. */
#include "s_a2m.h"

#ifdef _WIN32
#include <commdlg.h>

/* colors : "Bwrgbcmy" */
static const COLORREF COLORS[] = {
    RGB(  0,   0,   0),  /* BLACK */
    RGB(255, 255, 255),  /* WHITE */
    RGB(255,   0,   0),  /* RED */
    RGB(  0, 255,   0),  /* GREEN */
    RGB(  0,   0, 255),  /* BLUE */
    RGB(  0, 255, 255),  /* CYAN */
    RGB(255,   0, 255),  /* MAGENTA */
    RGB(255, 255,   0)   /* YELLOW */
};

/* Patterns (8 x 8 pixels) of the brushes 2 to 8: the color is that of the bits set to 0 */
static const WORD BRUSH_PATTERNS[][8] = {
    {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF},
    {0x7F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF},
    {0x7F, 0xFF, 0xFF, 0xFF, 0xF7, 0xFF, 0xFF, 0xFF},
    {0x77, 0xFF, 0xFF, 0xFF, 0xDD, 0xFF, 0xFF, 0xFF},
    {0x77, 0xFF, 0xDD, 0xFF, 0x77, 0xFF, 0xDD, 0xFF},
    {0x55, 0xFF, 0xAA, 0xFF, 0x55, 0xFF, 0xAA, 0xFF},
    {0x55, 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0xAA}
};

A2MPRINTER::~A2MPRINTER()
{
    close();
}

/**
 *  @brief Selects the printer and starts the print job.
 *
 *  @param [in] owner   owner window of the dialog box (may be null)
 *  @param [in] dialog  true to display the dialog box of the printer, false to use the default printer
 *                      with its current settings
 *  @return             0 on success, -1 on error or if the user has canceled the dialog box
 */
int A2MPRINTER::open(HWND owner, bool dialog)
{
    PRINTDLGA   pd = {};

    pd.lStructSize = sizeof(pd);
    pd.hwndOwner   = owner;
    pd.Flags       = PD_RETURNDC | PD_NOSELECTION | PD_NOPAGENUMS;
    if(!dialog) pd.Flags |= PD_RETURNDEFAULT;
    if(PrintDlgA(&pd) == 0) return(-1);

    if(pd.hDevMode)  GlobalFree(pd.hDevMode);
    if(pd.hDevNames) GlobalFree(pd.hDevNames);

    DOCINFOA    info = {};

    info.cbSize = sizeof(info);
    info.lpszDocName = "Wscr4";
    StartDocA(pd.hDC, &info);
    StartPage(pd.hDC);

    attach(pd.hDC);
    in_job = true;
    return(0);
}

/**
 *  @brief Ends the print job, if any (see open()), and frees the fonts, pens and brushes.
 */
void A2MPRINTER::close()
{
    if(in_job) {
        EndPage(hdc);
        EndDoc(hdc);
        DeleteDC(hdc);
        in_job = false;
    }
    detach();
}

/**
 *  @brief Draws on the device context dc: reads its resolution, creates the brushes and selects the
 *         default font.
 */
void A2MPRINTER::attach(HDC dc)
{
    hdc = dc;
    set_font('T', 10, 0, 0, 0);
    horzres = GetDeviceCaps(hdc, HORZRES);
    vertres = GetDeviceCaps(hdc, VERTRES);
    logx    = GetDeviceCaps(hdc, LOGPIXELSX);
    logy    = GetDeviceCaps(hdc, LOGPIXELSY);
    offsetx = GetDeviceCaps(hdc, PHYSICALOFFSETX);
    offsety = GetDeviceCaps(hdc, PHYSICALOFFSETY);

    brushes.push_back(CreateSolidBrush(RGB(255, 255, 255)));
    for(const WORD (&pattern)[8] : BRUSH_PATTERNS) {
        HBITMAP bitmap = CreateBitmap(8, 8, 1, 1, pattern);
        brushes.push_back(CreatePatternBrush(bitmap));
        DeleteObject(bitmap);
    }
}

/**
 *  @brief Frees the fonts, pens and brushes. The device context is not closed.
 */
void A2MPRINTER::detach()
{
    for(const FONT& font : fonts)   DeleteObject(font.handle);
    for(HBRUSH brush : brushes)     DeleteObject(brush);
    for(const PEN& pen : pens)      DeleteObject(pen.handle);
    fonts.clear();
    brushes.clear();
    pens.clear();
    cur_font = cur_brush = cur_pen = -1;
    cur_color = 0;
    hdc = nullptr;
}

/**
 *  @brief Starts a new page of the print job (if any) and selects again the color, font, pen and brush.
 */
void A2MPRINTER::form_feed()
{
    if(!in_job) return;
    EndPage(hdc);
    StartPage(hdc);

    SetTextColor(hdc, COLORS[cur_color]);
    if(cur_font >= 0)  SelectObject(hdc, fonts[cur_font].handle);
    if(cur_pen >= 0)   SelectObject(hdc, pens[cur_pen].handle);
    if(cur_brush >= 0) select_brush();
}

/**
 *  @brief Selects the font of the next texts.
 *
 *  @param [in] family      'C' (Courier), 'T' (Times), 'E' (barcode font, see the environment variable
 *                          SCR_FONT_BC) or other value (Arial)
 *  @param [in] size        size in points (10 if <= 0)
 *  @param [in] bold        1 if bold, 0 otherwise
 *  @param [in] italic      1 if italic, 0 otherwise
 *  @param [in] underline   0 = no, 1 = underlined, 2 = strikethrough, 3 = both
 */
void A2MPRINTER::set_font(int family, int size, int bold, int italic, int underline)
{
    if(size <= 0) size = 10;

    for(int i = 0 ; i < (int)fonts.size() ; i++) {
        const FONT& f = fonts[i];
        if(f.family == family && f.size == size && f.bold == bold && f.italic == italic && f.underline == underline) {
            if(i != cur_font) SelectObject(hdc, f.handle);
            cur_font = i;
            return;
        }
    }

    LOGFONTA    lf = {};
    std::string name;

    lf.lfHeight = -(size * GetDeviceCaps(hdc, LOGPIXELSY)) / 72;
    lf.lfCharSet = ANSI_CHARSET;
    lf.lfOutPrecision = OUT_DEVICE_PRECIS; /* JMP 02-04-98 */

    if(bold)   lf.lfWeight = 700;
    if(italic) lf.lfItalic = TRUE;
    if(underline & 1) lf.lfUnderline = TRUE; /* JMP 11-04-00 */
    if(underline & 2) lf.lfStrikeOut = TRUE; /* JMP 11-04-00 */
    switch(family) {
    case 'C' :
        lf.lfPitchAndFamily = FIXED_PITCH | FF_MODERN;
        name = "Courier";
        break;
    case 'T' :
        name = "Times";
        break;
    case 'E' :
        name = A2mStr(getenv("SCR_FONT_BC"));
        if(name.empty()) name = "Free 3 of 9";
        break;
    default :
        name = "Arial";
        break;
    }
    name.copy(lf.lfFaceName, LF_FACESIZE - 1);

    HFONT handle = CreateFontIndirectA(&lf);
    SelectObject(hdc, handle);
    fonts.push_back({family, size, bold, italic, underline, handle});
    cur_font = (int)fonts.size() - 1;
}

/**
 *  @brief Selects the color of the next texts and brushes (brushes 2 to 8 only).
 *
 *  @param [in] color   0 = black, 1 = white, 2 = red, 3 = green, 4 = blue, 5 = cyan, 6 = magenta, 7 = yellow
 */
void A2MPRINTER::set_color(int color)
{
    if(color < 0) color = 0;
    if(color == cur_color) return;
    if(color >= (int)std::size(COLORS)) color = 0;
    cur_color = color;
    SetTextColor(hdc, COLORS[color]);
}

void A2MPRINTER::select_brush()
{
    SelectObject(hdc, cur_brush == 0 ? GetStockObject(NULL_BRUSH) : brushes[cur_brush - 1]);
}

/**
 *  @brief Selects the brush of the next rectangles.
 *
 *  @param [in] brush   0 (or undefined brush) = transparent, 1 = white, 2 = solid color,
 *                      3 to 8 = 1, 2, 4, 8, 16, 32 pixels / 64
 */
void A2MPRINTER::set_brush(int brush)
{
    if(brush == cur_brush) return;
    cur_brush = (brush < 1 || brush > (int)brushes.size()) ? 0 : brush;
    select_brush();
}

/**
 *  @brief Selects the pen of the next lines and rectangles.
 *
 *  @param [in] type    0 = no pen, 1 = solid, 2 = dash, 3 = dot, 4 = dash-dot, 5 = dash-dot-dot
 *  @param [in] width   width in pixels (0: no pen)
 *  @param [in] color   see set_color()
 */
void A2MPRINTER::set_pen(int type, int width, int color)
{
    for(int i = 0 ; i < (int)pens.size() ; i++) {
        const PEN& p = pens[i];
        if(p.type == type && p.width == width && p.color == color) {
            if(i != cur_pen) SelectObject(hdc, p.handle);
            cur_pen = i;
            return;
        }
    }

    if(type == 0 || width == 0) {
        cur_pen = -1;
        SelectObject(hdc, GetStockObject(NULL_PEN));
        return;
    }

    int     style = PS_SOLID;

    switch(type) {
    case 2 : style = PS_DASH;       break;
    case 3 : style = PS_DOT;        break;
    case 4 : style = PS_DASHDOT;    break;
    case 5 : style = PS_DASHDOTDOT; break;
    }
    if(style != PS_SOLID) width = 0;

    if(color < 0 || color >= (int)std::size(COLORS)) color = 0;
    HPEN handle = CreatePen(style, width, COLORS[color]);
    SelectObject(hdc, handle);
    pens.push_back({type, width, color, handle});
    cur_pen = (int)pens.size() - 1;
}

/**
 *  @brief Prints the OEM text txt. (x, y): left end of its baseline, in pixels.
 */
void A2MPRINTER::print_string(int x, int y, const std::string& txt)
{
    std::string ansi = oem_to_ansi(txt);

    SetBkMode(hdc, TRANSPARENT);
    SetTextAlign(hdc, TA_BASELINE | TA_LEFT);
    TextOutA(hdc, x, y, ansi.c_str(), (int)ansi.size());
}

/**
 *  @brief Width and height (pixels) of the OEM text txt in the current font.
 */
SIZE A2MPRINTER::string_size(const std::string& txt) const
{
    SIZE        size = {};
    std::string ansi = oem_to_ansi(txt);

    GetTextExtentPoint32A(hdc, ansi.c_str(), (int)ansi.size(), &size);
    return(size);
}

/**
 *  @brief Draws a rectangle with the current pen, color and brush. (x, y): top left corner.
 */
void A2MPRINTER::rectangle(int x, int y, int w, int h)
{
    Rectangle(hdc, x, y, x + w, y + h);
}

/**
 *  @brief Draws a line with the current pen.
 */
void A2MPRINTER::line(int x0, int y0, int x1, int y1)
{
    MoveToEx(hdc, x0, y0, nullptr);
    LineTo(hdc, x1, y1);
}

/**
 *  @brief Draws the lines connecting the points with the current pen.
 */
void A2MPRINTER::polyline(const std::vector<POINT>& points)
{
    Polyline(hdc, points.data(), (int)points.size());
}

#endif
