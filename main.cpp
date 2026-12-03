#include "dll.h"

int main () {
    double_linked_list dll = {};
    potential_error    set_default_setting_status = set_default_settings(&dll);

    if (set_default_setting_status == OK) {
        insert_in_end(&dll, 10);                       // ячейка 1
        insert_in_end(&dll, 20);                       // ячейка 2
        insert_in_end(&dll, 30);                       // ячейка 3
        insert_in_beginning(&dll, 5);                  // ячейка 4
        insert_in_beginning(&dll, 1);                  // ячейка 5
        insert_in_end(&dll, 40);                       // ячейка 6
        insert_after_wp_logical(&dll, 3, 25);
    }
    const char* dot_workfile = "list_dump.dot";
    char svg_name[MAX_SVG_NAMESIZE] = {};

    potential_error export_status = export_to_dot(&dll, dot_workfile);

    if (export_status == OK) {
        int build_svg_status = build_svg(dot_workfile, svg_name);
        printf("build_svg_status: %d\n", build_svg_status);
        if (build_svg_status != 0) { return build_svg_status; }

        potential_error make_html_status = OK;
        for (int i = 0; i < 5; i++) { make_html_status = make_html(HTML_FILENAME, LOG_DIRNAME, svg_name, dll); }
        if (make_html_status != 0)  { return -1; }
    }

    else {
        return -2;
    }

    return 0;
}
