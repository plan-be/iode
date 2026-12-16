/* The A2M script language was created and developed by Jean-Marc Paul. */
#include "s_a2m.h"
#include "scr4/ini/s_ini.h"

/********************* Parameters *************************/

/* Public */

/**
 *  @brief CSV output.
 */
struct A2MCSV : A2MOUTPUT
{
    FILE    *ac_fd = nullptr;       /* Output file */

    ~A2MCSV() { if(ac_fd) fclose(ac_fd); }

    int end() override;

protected:
    int init(int ask) override;
    void print_par(A2MPAR& ap) override { write_par(ap, 0, 0); }
    void print_tbl(A2MTBL& at) override;
    void print_grf(A2MGRF& ag) override;

private:
    void write_par(A2MPAR& ap, int tbl, int tcol);
    void write_str(A2MPAR& ap, int n);
    void write_char(int ch);
};

/*NH*/
std::unique_ptr<A2MOUTPUT> A2mNewCsvOutput()
{
    return std::make_unique<A2MCSV>();
}

/* ================================================================
Interprète le contenu d'un fichier a2m et génère un fichier .csv.

&EN a2mfile = nom du fichier a2m à interpréter
&EN outfile = nom du fichier csv à générer

&RT La fonction retourne 0 si le processus s'est bien déroulé, -1 sinon.

La syntaxe des fichiers a2m est décrite dans un chapitre spécifique.

&TI Variables globales
──────────────────
Les variables globales suivantes peuvent être modifiées dans le programme.

&IT Variables influençant la lecture du fichier
──────────────────────────────────────────

&EN int A2M_ESCCH = caractère d'escape (enrichissements et caractères
    spéciaux) : '\'par défaut
&EN int A2M_CMDCH = caractère de commande ('.' par défaut)
    spéciaux)
&EN int A2M_DEFCH = caractère préfixant les macros ('&' par défaut)
&EN int A2M_SEPCH = caractère de séparation des cellules ('&' par défaut)
&EN int A2M_LFON = conserve les linefeed (1) ou non (0)
&EN int A2M_BLON = conserve les blancs (1) ou non (0)

&IT Variable influençant le fichier généré
──────────────────────────────────────

&EN int A2M_CSV_SEP = séparateur de cellules (défaut ';')
&EN int A2M_CSV_NA  = remplace le texte "--" par "#N/A"
&EN int A2M_CSV_QUOTE = caractère encadrant le texte des cellules
			(défaut '"');

&RT
&EN 0 en cas de succès
&EN -1 si le fichier ne peut être ouvert
&EN -2 si le fichier output n'a pu être créé


&SA A2mToRtf(), A2mToMif(), A2mToHtml(), A2mPrintError()
==================================================================== */

int A2mToCsv(const std::string& a2mfile, const std::string& outfile)
{
    A2MCSV  out;

    return A2mConvert(a2mfile, out, outfile, 0);
}

/*NH*/
int A2MCSV::init(int ask)
{
    ac_fd = fopen(ou_outfile.c_str(), "w+");
    if(ac_fd == 0) return(-2);
    return(0);
}

/*NH*/
int A2MCSV::end()
{
    fclose(ac_fd);
    ac_fd = nullptr;
    return(0);
}

/*NH*/
void A2MCSV::write_par(A2MPAR& ap, int tbl, int tcol)
{
    int     i;

    if(ap.ap_strs.no_line()) return;
    ap.set_ppr();

    fprintf(ac_fd, "\"");
    if(ap.ap_ppr.pp_bullet) {
	for(i = 0 ; i < ap.ap_lmarg / 8 ; i++) fprintf(ac_fd, " ");
	fprintf(ac_fd, " - ");
	}

    for(i = 0 ; i < ap.ap_strs.size() ; i++)
	write_str(ap, i);

    fprintf(ac_fd, "\"");
    if(tbl == 0) fprintf(ac_fd, "\n");
    else         fprintf(ac_fd, "%c", A2M_CSV_SEP);
}

/*NH*/
void A2MCSV::write_str(A2MPAR& ap, int n)
{
    A2MSTR  *as = &ap.ap_strs[n];
    std::string buf;

    if(A2M_NUMBERS && n == 0 && ap.ap_ppr.pp_number >= 1) {
	A2mCalcNumbering(ap.ap_ppr.pp_number - 1, buf);
	for(char c : buf) write_char(c);
	}

    switch(as->as_type) {
	case A2M_TEXT :
	    if(A2M_CSV_NA && as->as_txt == "-.-")
		fprintf(ac_fd, "#N/A");
	    else {
		for(U_ch c : as->as_txt)
		    write_char(c);
		}
	    break;

	case A2M_NEWLINE : fprintf(ac_fd, "\n"); break;
	case A2M_TAB : fprintf(ac_fd, " "); break;
	}
}

/*NH*/
void A2MCSV::write_char(int ch)
{
    if(ch == A2M_CSV_QUOTE)
	fprintf(ac_fd, "%c%c",A2M_CSV_QUOTE, A2M_CSV_QUOTE);
    else if(ch == '\t')
	fprintf(ac_fd, " ");
    else
	fprintf(ac_fd, "%c", SCR_OemToAnsiChar(ch));
}

/*NH*/
void A2MCSV::print_tbl(A2MTBL& at)
{
    A2MTC   *tc;
    int     i, j;

    if(at.at_title) write_par(*at.at_title, 0, 0);

    for(i = 0 ; i < (int)at.at_tls.size() ; i++) {
	if(at.at_tls[i].atl_type) {
	    fprintf(ac_fd, "\n");
	    continue;
	    }
	for(j = 0 ; j < at.at_nc ; j++) {
	    tc = &at.at_tls[i].atl_tcs[j];
	    if(tc->atc_par) write_par(*tc->atc_par, 1, j);
	    }

	fprintf(ac_fd, "\n");
	}

    if(at.at_footnote) write_par(*at.at_footnote, 0, 0);
}

/*NH*/
void A2MCSV::print_grf(A2MGRF& ag)
{
    fprintf(ac_fd, "\"*** GRAPH ***\"\n");
}

