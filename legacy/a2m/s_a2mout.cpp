/* The A2M script language was created and developed by Jean-Marc Paul. */
#include "s_a2m.h"

extern int  A2M_CUROBJ;

/**
 *  @brief Starts the output: creates the output file(s).
 *
 *  @param [in] outfile output file (title of the job for the printer)
 *  @param [in] ask     parameter of the format: help file for RTF and HTML, dialog box for the printer
 *  @param [in] pprs    catalog of the paragraph tags of the A2M file to print
 *  @return             0 on success, another value on error
 */
int A2MOUTPUT::begin(const std::string& outfile, int ask, const std::shared_ptr<A2MPPRCAT>& pprs)
{
    ou_outfile = outfile;
    ou_pprs = pprs;
    A2M_CUROBJ = 1;
    return init(ask);
}

/**
 *  @brief Prints the object ao and frees it.
 */
void A2MOUTPUT::add_obj(std::unique_ptr<A2MOBJ> ao)
{
    print_obj(*ao);
}

/**
 *  @brief Displays a message and prints the object ao (not freed).
 */
void A2MOUTPUT::print_obj(A2MOBJ& ao)
{
    A2mMessage("Printing Object " + std::to_string(A2M_CUROBJ++));
    print_content(ao);
}

/**
 *  @brief Calls the method of the output format that prints the content of the object ao.
 *         The objects of the other types (A2M_LINE, A2M_GOTO...) are only printed by the GDI output.
 */
void A2MOUTPUT::print_content(A2MOBJ& ao)
{
    switch(ao.ao_type) {
    case A2M_PAR:
        print_par(*ao.get<A2MPAR>());
        break;
    case A2M_TBL:
        print_tbl(*ao.get<A2MTBL>());
        break;
    case A2M_GRF:
        print_grf(*ao.get<A2MGRF>());
        break;
    case A2M_TOPIC:
        print_topic(*ao.get<A2MTOP>());
        break;
    case A2M_TOPICALIAS:
        print_topic_alias(*ao.get<A2MTOP>());
        break;
    case A2M_PAGE:
        print_page(*ao.get<A2MPAGE>());
        break;
    default:
        break;
    }
}

/**
 *  @brief Creates the output of the destination dest (A2M_DESTRTF, A2M_DESTHTML...).
 *
 *  @return     the output, or nullptr if nothing is to be printed (A2M_DESTDUMMY), if dest is not an
 *              output format (A2M_DESTA2M) or if it is not supported (EMF and WMF if NOEMF is defined)
 */
std::unique_ptr<A2MOUTPUT> A2mNewOutput(int dest)
{
    switch(dest) {
#if defined(DOSWIN) || defined(SCRW32) || defined(WINDOWS)
    case A2M_DESTGDIPRT: return A2mNewGdiPrinterOutput(0L);
#ifndef NOEMF // Suppression des EMF/WMF pour iodew
    case A2M_DESTGDIEMF: return A2mNewGdiEMFOutput(120, 90);
    case A2M_DESTGDIWMF: return A2mNewGdiWMFOutput(120, 90);
#endif
#endif
    case A2M_DESTRTF:    return A2mNewRtfOutput();
    case A2M_DESTHTML:   return A2mNewHtmlOutput();
    case A2M_DESTFRM:    return A2mNewMifOutput();
    case A2M_DESTCSV:    return A2mNewCsvOutput();
    case A2M_DESTTCHRT:  return A2mNewChrtOutput();
    default:             return nullptr;
    }
}

/**
 *  @brief Reads the file a2mfile and prints its objects to the output out.
 *
 *  @param [in]      a2mfile    A2M file to read
 *  @param [in, out] out        output
 *  @param [in]      outfile    see A2MOUTPUT::begin()
 *  @param [in]      ask        see A2MOUTPUT::begin()
 *  @return                     0 on success, -1 if a2mfile cannot be read, -2 if the output cannot be created
 */
int A2mConvert(const std::string& a2mfile, A2MOUTPUT& out, const std::string& outfile, int ask)
{
    int     rc;

    if(out.uses_topics()) A2mReadTopics(a2mfile);  /* JMP 17-05-99 */
    {
        A2MFILE af(a2mfile, 0);

        if(!af.is_open()) rc = -1;
        else if(out.begin(outfile, ask, af.af_pprs)) rc = -2;
        else {
            while(std::unique_ptr<A2MOBJ> ao = af.read_obj())
                out.add_obj(std::move(ao));
            rc = out.end();
        }
    }
    if(out.uses_topics()) A2mFreeTopics();  /* JMP 24-05-99 */
    return rc;
}
