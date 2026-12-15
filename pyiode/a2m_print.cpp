#include "api/iode_scr4.h"
#include "legacy/a2m/s_a2m.h"

void set_page_header(char* c_page_header, size_t length_page_header)
{
    A2M_PGHEAD = std::string(c_page_header);
}

void set_page_footer(char* c_page_footer, size_t length_page_footer)
{
    A2M_PGFOOT = std::string(c_page_footer);
}

void set_curtag(char* c_curtag)
{
    A2M_CURTAG = std::string(c_curtag).substr(0, 40);
}

void set_a2m_html_body(char* c_a2m_html_body, size_t length_a2m_html_body)
{
    A2M_HTML_BODY = std::string(c_a2m_html_body);
}

void set_a2m_html_title(char* c_a2m_html_title, size_t length_a2m_html_title)
{
    A2M_HTML_TITLE = std::string(c_a2m_html_title);
}
