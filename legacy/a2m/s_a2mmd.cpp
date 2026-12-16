/* The A2M script language was created and developed by Jean-Marc Paul. */
#include "s_a2m.h"
#include "scr4/ini/s_ini.h"

/********************* Parameters *************************/

/* Public */
int     A2M_MD_OEMTOANSI = 1;     /* JMP 16-08-10 */
int     A2M_MD_GIFTOBMP = 0, A2M_MD_GIFTOPNG = 0;
int     A2M_MD_TOC = 1;
int     A2M_MD_TTITLE = 1;

/**
 *  @brief Markdown output.
 */
struct A2MMD : A2MOUTPUT
{
    FILE    *md_fd = nullptr;           /* Output file */
    A2MFNT  md_curfont = {};            /* Current attributes (opened and not yet closed) */
    std::vector<std::string> md_toc;    /* Lines of the table of contents */
    int     md_prev = 0;                /* Previous paragraph: 'H'eader, 'L'ist, 'C'ode, 'P'aragraph */
    std::string md_href;                /* Link of the current reference */

    ~A2MMD() { if(md_fd) fclose(md_fd); }

    int end() override;
    bool uses_topics() const override { return true; }

protected:
    int init(int ask) override;
    void print_par(A2MPAR& ap) override { write_par(ap, 0, 0); }
    void print_tbl(A2MTBL& at) override;

private:
    std::string calc_reset_attr();
    std::string calc_attr(A2MPAR& ap, int n, const A2MFNT& fntt);
    std::string calc_str(A2MPAR& ap, int n, const std::optional<A2MFNT>& fntt, int tbl, int code);
    std::string calc_strs(A2MPAR& ap, const std::optional<A2MFNT>& fnt, int tbl, int code);
    std::string calc_par(A2MPAR& ap, int tbl, int tcol);
    void write_par(A2MPAR& ap, int tbl, int tcol);
    void write_fnotes();
    void print_anchor(const std::string& ref);
};

/*NH*/
std::unique_ptr<A2MOUTPUT> A2mNewMDOutput()
{
    return std::make_unique<A2MMD>();
}

/* ================================================================
Interprète le contenu d'un fichier a2m et génère un fichier .md.

&EN a2mfile = nom du fichier a2m à interpréter
&EN outfile = nom du fichier md à générer

&RT La fonction retourne 0 si le processus s'est bien déroulé, -1 sinon.

La syntaxe des fichiers a2m est décrite dans un chapitre spécifique.


&TI Variables globales
──────────────────
Les variables globales décrites dans le fichier .ini peuvent également
être modifiées dans le programme.

&IT Variables influençant la lecture du fichier
──────────────────────────────────────────
Ces variables sont définies dans la secion [A2M] du fichier ini.

&EN int A2M_ESCCH = caractère d'escape (enrichissements et caractères
    spéciaux) : '\'par défaut
&EN int A2M_CMDCH = caractère de commande ('.' par défaut)
    spéciaux)
&EN int A2M_DEFCH = caractère préfixant les macros ('&' par défaut)
&EN int A2M_SEPCH = caractère de séparation des cellules ('&' par défaut)
&EN int A2M_LFON = conserve les linefeed (1) ou non (0)
&EN int A2M_BLON = conserve les blancs (1) ou non (0)
&EN std::string A2M_CURTAG = paragraphe par défaut ("par_0")

&IT Variables influençant le fichier généré
───────────────────────────────────────
Ces variables sont définies dans la section [HTML] du fichier .ini.

&EN int A2M_FONTSIZE = taille par défaut des caractères dans les
    paragraphes (10 pts par défaut)
&EN int A2M_FONTINCR = incrément de taille de caractères (2 par défaut)
&EN int A2M_TFONTSIZE = taille par défaut des caractères dans les
    tableaux (8 pts par défaut)
&EN int A2M_FONTFAMILY = police de caractère par défaut ('H', 'T' ou 'C')
&EN int A2M_TSHADING_COL[2] = couleurs de la brosse de hachurage des
    titres([0]) et corps([1]) des tableaux
&EN2 0 = noir
&EN2 1 = blanc
&EN2 2 = rouge
&EN2 3 = vert
&EN2 4 = bleu
&EN2 5 = cyan
&EN2 6 = magenta
&EN2 7 = jaune

&EN int A2M_TSHADING_BRUSH[2] = brosse de hachurage des titres([0]) et
    corps([1]) des tableaux
&EN2 7 = 50%
&EN2 6 = 25%
&EN2 5 = 12%
&EN2 4 = 6%
&EN2 3 = 3%
&EN2 0-2 = 0%

&EN int A2M_MD_TCOLOR = 1 (dft) pour impression en couleur des
    tableaux, 0 en B/W
&EN int A2M_MD_TBORDER = épaisseur des cadres des tableaux (1 par dft)
&EN U_ch *A2M_MD_TITLE = titre du fichier html
&EN U_ch *A2M_MD_BODY = contenu du tag <BODY> du fichier HTML
&EN int A2M_MD_LTGT = 0 si les caractères < et > doivent apparaître
    comme tel en HTML (&lt;) et non interprétés comme tag (on mettra 0
    dans ce cas).
&EN int A2M_MD_TTITLE = 1 pour inclure le titre des tableaux dans le tableau
&EN int A2M_MD_AUTOLINK = 0 pour supprimer la création automatique de liens
    par l'analyse des sujets d'aide (accélère le traitement)

&RT
&EN 0 en cas de succès
&EN -1 si le fichier ne peut être ouvert
&EN -2 si les fichiers output n'ont pu être créés


&SA A2mToRtf(), A2mToMif(), A2mToMif(), A2mPrintError()
==================================================================== */

int A2mToMD(const std::string& a2mfile, const std::string& outfile)
{
    A2MMD   out;

    return A2mConvert(a2mfile, out, outfile, 0);
}


/*NH*/
int A2MMD::init(int ask)
{
    md_fd = fopen(ou_outfile.c_str(), "w+");
    if(md_fd == 0) return(-2);

    A2mFreeFNotes(); /* JMP 05-09-99 */

    return(0);
}


// returns the content of the file filename (read in text mode), "" if it cannot be read
static std::string A2mReadFile(const std::string& filename)
{
    std::string txt;
    int         ch;

    FILE *fd = fopen(filename.c_str(), "r");
    if(fd == 0) return(txt);
    while((ch = getc(fd)) != EOF) txt += (char)ch;
    fclose(fd);
    return(txt);
}


/*NH*/
int A2MMD::end()
{
    // Sauve les footnotes
    write_fnotes();

    // Ferme le fichier .md et relit son contenu
    fclose(md_fd);
    std::string str_md = A2mReadFile(ou_outfile);

    // Recr�e le fichier .md
    md_fd = fopen(ou_outfile.c_str(), "w+");
    if(md_fd == 0) return(-2);

    // Header
    fprintf(md_fd, "<!-- This content was generated by scr4w_amd -->\n\n");

    // Sauve la TOC puis la vide
    if(A2M_MD_TOC && !md_toc.empty()) {
        fprintf(md_fd, "# %s\n\n", "Table of Contents");
        std::string toc;
        for(size_t i = 0; i < md_toc.size(); i++) {
            if(i > 0) toc += "\n";
            toc += md_toc[i];
        }
        fprintf(md_fd, "\n\n%s", toc.c_str());
        md_toc.clear();
    }

    // Sauve le texte principal
    fprintf(md_fd, "\n\n%s", str_md.c_str());

    fclose(md_fd);
    md_fd = nullptr;
    return(0);
}

// returns the Markdown codes closing the current attributes (md_curfont) and resets them
std::string A2MMD::calc_reset_attr()
{
    std::string buf;

    /* RESET */
    if(md_curfont.af_family) {
        buf += "`";
        md_curfont.af_family = 0;
    }    
      
    if(md_curfont.af_pos == -1) {
        buf += "</sub>";
        md_curfont.af_pos = 0;
    }    

    if(md_curfont.af_pos == 1) {
        buf += "</sup>";
        md_curfont.af_pos = 0;
    }    

    if(md_curfont.af_italic) {
        buf += "*";
        md_curfont.af_italic = 0;
    }    

    if(md_curfont.af_bold) {
        buf += "**";
        md_curfont.af_bold = 0;
    }    

    if(md_curfont.af_underline) {
        buf += "*";
        md_curfont.af_underline = 0;
    }    

    if(md_curfont.af_strike) {
        buf += "~~";
        md_curfont.af_strike = 0;
    }    
    
    return(buf);
}

/*NH*/
// returns the Markdown codes changing the attributes of the string n-1 (or fntt) to those of the string n
std::string A2MMD::calc_attr(A2MPAR& ap, int n, const A2MFNT& fntt)
{
    A2MFNT  fnt, fntp;
    std::string buf;

    ap.set_font(ap.ap_strs[n], fnt);

    if(n) ap.set_font(ap.ap_strs[n - 1], fntp);
    else memcpy(&fntp, &fntt, sizeof(A2MFNT));

    /* RESET */
    if(fnt.af_family != 'C' && fntp.af_family == 'C')
    {
        buf += "`";
        md_curfont.af_family = 0;
    }

    if(fnt.af_pos != -1 && fntp.af_pos == -1)
    {
        buf += "</sub>";
        md_curfont.af_pos = 0;
    }

    if(fnt.af_pos != 1 && fntp.af_pos == 1)
    {
        buf += "</sup>";
        md_curfont.af_pos = 0;
    }

    if(!fnt.af_italic && fntp.af_italic)
    {
        buf += "*";
        md_curfont.af_italic = 0;
    }

    if(fnt.af_pos == 0 && fntp.af_pos == -1)
    {
        md_curfont.af_pos = 0;
    }

    if(fnt.af_pos == 0 && fntp.af_pos == 1)
    {
        md_curfont.af_pos = 0;
    }

    if(!fnt.af_bold && fntp.af_bold)
    {
        buf += "**";
        md_curfont.af_bold = 0;
    }

    if(!fnt.af_underline && fntp.af_underline)
    {
        buf += "*";
        md_curfont.af_underline = 0;
    }

    if(!fnt.af_strike && fntp.af_strike)
    {
        buf += "~~";
        md_curfont.af_strike = 0;
    }


    /* SET */
    if(fnt.af_family == 'C' && fntp.af_family != 'C')
    {
        buf += "`";
        md_curfont.af_family = 1;
        return(buf); // On ne set rien d'autre dans ce cas car si en mode "code" les autres attributs ne sont pas traduits (** reste ** par ex.)
    }

    if(fnt.af_pos == -1 && fntp.af_pos != -1)
    {
        buf += "<sub>";
        md_curfont.af_pos = -1;
    }

    if(fnt.af_pos == 1 && fntp.af_pos != 1)
    {
        buf += "<sup>";
        md_curfont.af_pos = 1;
    }
    
    if(fnt.af_strike && !fntp.af_strike)
    {
        buf += "~~";
        md_curfont.af_strike = 1;
    }

    if(fnt.af_underline && !fntp.af_underline)
    {
        buf += "*";
        md_curfont.af_underline = 1;
    }

    if(fnt.af_bold && !fntp.af_bold)
    {
        buf += "**";
        md_curfont.af_bold = 1;
    }

    if(fnt.af_italic && !fntp.af_italic)
    {
        buf += "*";
        md_curfont.af_italic = 1;
    }

    return(buf);
}


/**
 *  @brief Retourne le caractère escapé si nécessaire
 *  
 *  @param [in] ch   int    le caractère à escaper
 *  @param [in] code int    1 si on est dans une section code et qu'il ne faut pas l'escaper
 *  @return          std::string le caract�re, pr�c�d� de \\ si escap�
 *
 */
static std::string A2mMDCalcChar(int ch, int code)
{
    std::string buf;

    if(A2M_MD_OEMTOANSI) ch = SCR_OemToAnsiChar(ch);
    //if(U_is_in(ch, "\\`*_{}[]<>()#+-.!|"))
    if(code == 0 && U_is_in(ch, "\\`*_{}[]#+-!|"))
        buf += '\\';
    buf += (char)ch;

    return(buf);
}

/*NH*/
static std::string A2mMDAFrame(const std::string& filename)
{
    std::string buf = filename;

    if(A2M_MD_GIFTOBMP && U_index((U_ch *)buf.c_str(), (U_ch *)".gif") > 0)
        buf = A2mChangeExt(filename, "bmp");
    if(A2M_MD_GIFTOPNG && U_index((U_ch *)buf.c_str(), (U_ch *)".gif") > 0) /* JMP 23-08-2015 */
        buf = A2mChangeExt(filename, "png");         /* JMP 23-08-2015 */

    // ![Tux, the Linux mascot](/assets/images/tux.png)
    return("![](" + buf + ")");
}

static std::string A2mMDFNote(const std::string& ref)
{
    A2mAddFNote(ref);
    return("[^" + std::to_string(A2M_FNOTES.size()) + "] ");
}

/*NH*/
void A2MMD::write_fnotes()
{
    int     i;

    if(A2M_FNOTES.empty()) return;
    
    fprintf(md_fd, "\n\n");
    for(i = 0 ; i < (int)A2M_FNOTES.size() ; i++) {
        fprintf(md_fd, "[^%d]: %s\n", i + 1, A2M_FNOTES[i].c_str());
    }
}

// fntt: font of the previous string (not set: the attributes are not translated)
std::string A2MMD::calc_str(A2MPAR& ap, int n, const std::optional<A2MFNT>& fntt, int tbl, int code)
{
    A2MSTR          *as = &ap.ap_strs[n];
    std::string     txt;

    if(fntt) {
        txt += calc_attr(ap, n, *fntt);
    }
    if(A2M_NUMBERS && n == 0 && ap.ap_ppr.pp_number >= 1) {
        std::string num;
        A2mCalcNumbering(ap.ap_ppr.pp_number - 1, num);
        for(char c : num) {
            txt += A2mMDCalcChar(c, code);
        }
    }

    switch(as->as_type) {
    case A2M_TEXT :
        for(U_ch c : as->as_txt) {
            txt += A2mMDCalcChar(c, code || md_curfont.af_family == 1);
                     // code || md_curfont.af_family == 1 : Pas de translation des char sp�ciaux si dans un PRE ou dans un ~c..~C
        }
        return(txt);

    case A2M_IMAGEFR:
    case A2M_IMAGER:
    case A2M_IMAGEF:
    case A2M_IMAGE :
        txt += A2mMDAFrame(as->as_txt);
        return(txt);
    case A2M_ANCHOR :
        print_anchor(as->as_txt);
        return(txt);
    case A2M_FNOTE :
        txt += A2mMDFNote(as->as_txt);
        return(txt);
    case A2M_BHREF:
        md_href = as->as_txt;
        txt += "[";
        return(txt);
    case A2M_EHREF:
        txt += "](";
        if(!md_href.empty()) {
            txt += md_href;
            md_href.clear();
        }
        txt += ")";
        return(txt);
    case A2M_NEWLINE :
        if(code)
            txt += "\n";
        else
            txt += "\n\n";
        return(txt);
    case A2M_TAB :
        txt += " ";
        return(txt);
    case A2M_TOPIC  :                              // the topic links are not translated in Markdown
        break;
    case A2M_ETOPIC :                              /* JMP 29-04-99 */
        break;
    }

    return(txt);
}


std::string A2MMD::calc_strs(A2MPAR& ap, const std::optional<A2MFNT>& fnt, int tbl, int code)
{
    std::string txt;

    for(int i = 0 ; i < (int)ap.ap_strs.size() ; i++)
        txt += calc_str(ap, i, fnt, tbl, code);
    txt += calc_reset_attr();

    return(txt);
}

/*NH*/
static void A2mMDFindTag(A2MPPR& pp, std::string& tag)
{
    if(pp.pp_html)                      tag = "H" + std::to_string(pp.pp_html);
    else if(pp.pp_bullet)               tag = "LI";
    else if(pp.pp_fnt.af_family == 'C') tag = "PRE";
    else                                tag = "P";      // also for the greek font
}

/*NH*/
static void A2mMDCalcTagFnt(const std::string& tag, A2MFNT& fnt)
{
    memset(&fnt, 0, sizeof(A2MFNT));

    fnt.af_size = 12;
    fnt.af_family = 'T';

    if(tag[0] == 'H') {
        fnt.af_size = 20 - 2 * atoi(tag.c_str() + 1);
        fnt.af_bold = 1;
    }

    if(tag == "PRE") {
        fnt.af_size = 10;
        fnt.af_family = 'C';
    }
}

/*NH*/
std::string A2MMD::calc_par(A2MPAR& ap, int tbl, int tcol)
{
    int         i;
    std::string tag;
    A2MFNT      fntd;
    std::string txt, tit, bullets;

    if(ap.ap_strs.no_line()) return(txt);
    ap.set_ppr();
    A2mMDFindTag(ap.ap_ppr, tag);

    A2mMDCalcTagFnt(tag, fntd);
    memset(&md_curfont, 0, sizeof(A2MFNT));

    if(tbl == 0 || !ap.ap_tag.empty()) {
        // Ajouter une ligne blanche en fin de listes LI
        if(md_prev == 'L' && tag[0] != 'L')
            txt += "\n";

        if(tag[0] == 'H') {
            // bullets: d�but de la ligne "   - "
            for(i = 0 ; i < atol(tag.c_str() + 1) ; i++) {
                txt += "#";
                if(i > 0) bullets += "  ";
            }

            tit = calc_strs(ap, fntd, tbl, 0);

            // bullets = pour la TOC � la fin
            bullets += "- [" + tit + "](#T" + std::to_string(md_toc.size() + 1) + ")";
            md_toc.push_back(bullets);

            // Partie principale avec ou sans link selon A2M_MD_HELP
            txt += " " + tit;
            if(!tbl) {
                if(A2M_MD_TOC)
                    txt += " {#T" + std::to_string(md_toc.size()) + "}\n\n";
                else
                    txt += "\n\n";
            }
            md_prev = 'H';
        }

        else if(tag[0] == 'L') {
            txt += "- " + calc_strs(ap, fntd, tbl, 0) + "\n";
            md_prev = 'L';
        }

        else if(tag == "PRE") {
            txt += "```\n" + calc_strs(ap, std::nullopt, tbl, 1) + "\n```";
            if(!tbl) txt += "\n\n";
            md_prev = 'C';
        }
        else {
            txt += calc_strs(ap, fntd, tbl, 0);
            if(!tbl) txt += "\n\n";
            md_prev = 'P';
        }
    }

    return(txt);
}

/*NH*/
void A2MMD::write_par(A2MPAR& ap, int tbl, int tcol)
{
    fprintf(md_fd, "%s", calc_par(ap, tbl, tcol).c_str());
}

/*NH*/
void A2MMD::print_tbl(A2MTBL& at)
{
    A2MTC   *tc;
    int     i, j, firstline = 1;
    int     b = at.at_border;

    // TITLE
    if(A2M_MD_TTITLE && at.at_title && !at.at_title->ap_strs.no_line()) {
        // TH
        fprintf(md_fd, "\n**");
        write_par(*at.at_title, 1, 0);
        fprintf(md_fd, "**\n\n");
    }

    // BODY
    for(i = 0 ; i < (int)at.at_tls.size() ; i++) {
        // <TD> or <TH> ? + Classe par défaut en fonction thead ou pas
        
        // Ligne dans le tableau 
        if(at.at_tls[i].atl_type != 0) continue; // .tl, .theader, ...

        // Boucle sur les cells
        for(j = 0 ; j < at.at_nc ; j++) {
            tc = &at.at_tls[i].atl_tcs[j];
            fprintf(md_fd, "|");
            if(tc->atc_par) write_par(*tc->atc_par, 1, j);   // null for the cells covered by a span (&2C...)
        }
        fprintf(md_fd, "|\n");
        
        // Si premiçre ligne => |----|
        if(firstline == 1) {
            for(j = 0 ; j < at.at_nc ; j++) {
                tc = &at.at_tls[i].atl_tcs[j];
                switch(tc->atc_center) {
                case 1:
                    fprintf(md_fd, "|:----:");
                    break;
                case 2:
                case 3:
                    fprintf(md_fd, "|----:");
                    break;
                default :
                    fprintf(md_fd, "|:---");
                    break;
                }
            }
            fprintf(md_fd, "|\n"); 
            firstline = 0;
        }
    }
    fprintf(md_fd, "\n");        
}

/*NH*/
void A2MMD::print_anchor(const std::string& ref)
{
    int     aa_nb;

    aa_nb = A2mFindAnchor(ref);
    if(aa_nb < 0) return;
    for(A2MOBJ& ao : A2M_ANCHORS[aa_nb].aa_aos)
        print_obj(ao);
}
