#include "dll.h"

// TODO - добавить HEAD
// TODO - перенести last free на poison index NULL_RIGHT
// REVIEW - в остальном всё готово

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

potential_error set_default_settings(double_linked_list*  ptr_on_dll) {
    assert(ptr_on_dll != NULL);

    (ptr_on_dll->previous_index)[0] = 0;  // 0 следующий  для служебной ячейки
    (ptr_on_dll->next_index)[0]     = 0;  // 0 предыдущий для служебной ячейки

    for (LIST_SIZE_TYPE i = 1; i < SIZE_OF_LIST; i++) {
        (ptr_on_dll->data)[i]           = FREE_POISON_VALUE;        // все значения равны FREE_POISON_VALUE
        (ptr_on_dll->next_index)[i]     = i + 1;                    // у свободной ячейки n следующая свободная = n+1
        (ptr_on_dll->previous_index)[i] = FREE_POISON_INDEX;        // все предыдущие ячейки у свободных равны FREE_POISON_INDEX
    }
    
    (ptr_on_dll->next_index)[SIZE_OF_LIST - 1] = NO_MORE_FREE;  // у последней свободной ячейки больше нет свободной ячейки за ней
    (ptr_on_dll->data)[0] = TECHNICAL;                          // техническое значение
     ptr_on_dll->size = 0;                                      // размер равен нулю по умолчанию
     ptr_on_dll->free = 1;                                      // первая свободная ячейка по умолчанию равен единице

    return OK;
}
// NOTE - это вставка / удаление ПО ФИЗИЧЕСКОМУ ИНДЕКСУ!!!!

potential_error insert_in_beginning(double_linked_list* ptr_on_dll, NODE_DATA_TYPE element) {
    potential_error insert_in_beginning_status = insert_after_wp(ptr_on_dll, 0, element);
    
    return insert_in_beginning_status;
}

potential_error insert_in_end(double_linked_list* ptr_on_dll, NODE_DATA_TYPE element) {
    if (ptr_on_dll == NULL) { return NULL_PTR; } // тут лучше сделать эту проверку поскольку я уже разыменовал ptr_on_dll до проверки внутри insert_after_wp

    potential_error insert_in_end_status = insert_after_wp(ptr_on_dll, ptr_on_dll->previous_index[0], element);
    
    return insert_in_end_status;
}

potential_error insert_after_wp(double_linked_list* ptr_on_dll, LIST_SIZE_TYPE wished_index, NODE_DATA_TYPE element) {
    // REVIEW - Договоримся об одной семантике: insert_element_in_wishing_position(dll, idx, element) 
    // вставляет новый элемент сразу после физической ячейки idx 
    potential_error basic_dll_verify_status = basic_verify(ptr_on_dll, wished_index, INSERT);
    if (basic_dll_verify_status != OK) { return basic_dll_verify_status; }

    NODE_DATA_TYPE* ptr_on_data_array = ptr_on_dll->data;
    LIST_SIZE_TYPE* ptr_on_next       = ptr_on_dll->next_index;
    LIST_SIZE_TYPE* ptr_on_prev       = ptr_on_dll->previous_index;

    // вставляем 25 между 20 и 69
    // 20 -> 25 -> 69

    LIST_SIZE_TYPE new_home = ptr_on_dll->free;       // куда будем записывать
    ptr_on_dll->free = ptr_on_next[ptr_on_dll->free]; // обновили новый свободный элемент

    ptr_on_data_array[new_home] = element;            // поместили значение по первому свободному индексу

    LIST_SIZE_TYPE right = ptr_on_next[wished_index]; // взяли ИНДЕКС 69-ки

    ptr_on_next[wished_index] = new_home;             // 20-ка указывает на 25
    ptr_on_prev[right] = new_home;                    // 69-ка указывает на 25

    ptr_on_next[new_home] = right;                    // 25-ка указывает на 69
    ptr_on_prev[new_home] = wished_index;             // 25-ка указывает на 20

    ptr_on_dll->size += 1;                            // увеличили размер списка на единицу

    return OK;
}   

potential_error delete_on_wp(double_linked_list* ptr_on_dll, LIST_SIZE_TYPE wished_index) {
    // удаляем элемент после определённого индекса
    // 20 -> 25 -> 69
    // хотим удалить 25

    potential_error basic_dll_verify_status = basic_verify(ptr_on_dll, wished_index, DELETE);
    if (basic_dll_verify_status != OK) { return basic_dll_verify_status; }
    
    LIST_SIZE_TYPE* ptr_on_next = ptr_on_dll->next_index;
    LIST_SIZE_TYPE* ptr_on_prev = ptr_on_dll->previous_index;

    /*  
        в итоге размер списка уменьшиться на единицу, 
        25-ка будет добавлена в начало цепочки free, 
        удалим связи 20 -> 25 и 25 -> 69
        поставим пойзоновский элемент где была 25
        prev у 25 = FREE_POISON_VALUE а next будет равен бывшему первому элементу в цепочке free
    */ 

    LIST_SIZE_TYPE right = ptr_on_next[wished_index]; // получили соседа справа
    LIST_SIZE_TYPE left  = ptr_on_prev[wished_index]; // получили соседа слева

    ptr_on_next[left]  = right; // 20-ке поставили 69
    ptr_on_prev[right] = left; // 69-ке поставили 20    
    
    ptr_on_next[wished_index] = ptr_on_dll->free;       // теперь следующий свободный элемент после 25 - это тот, который был до этого первым свободным элементом
    ptr_on_dll->free = wished_index;                    // теперь 25 является первым свободным элементом
    ptr_on_prev[wished_index] = FREE_POISON_INDEX;      // поскольку теперь 25 - свободный элемент

    ptr_on_dll->size -= 1;                              // обязательно делаем уменьшение размера на единичку

    return OK;
}

// NOTE - это вставка по логическому индексус
// ->
potential_error insert_after_wp_logical(double_linked_list* ptr_on_dll, LIST_SIZE_TYPE wished_index, NODE_DATA_TYPE element) {
    // Эта функция должна являться оберткой над уже существующей функцией вставки по индексу
    potential_error basic_dll_verify_status = basic_verify(ptr_on_dll, wished_index, INSERT);
    if (basic_dll_verify_status != OK) { return basic_dll_verify_status; }

    LIST_SIZE_TYPE* ptr_on_next = ptr_on_dll->next_index;
    
    /* 
        вставка после n-ого логического индекса - потому что наша физическа вставка работает по принципу вставить ПОСЛЕ
        просто получаем циклом индекс и вызываем функцию вставки
    */  

    LIST_SIZE_TYPE dest_index = 0; // в случае, если wished_index = 0, то мы делаем вставку после 0-го - на первую позицию

    for (LIST_SIZE_TYPE i = 0; i < wished_index; i++) {
        dest_index = ptr_on_next[dest_index];
    }

    potential_error validate_dest_justincase = basic_verify(ptr_on_dll, dest_index, INSERT);
    if (validate_dest_justincase != OK) { return validate_dest_justincase; }

    // TODO - обернуть в функцию

    potential_error insert_after_wp_status = insert_after_wp(ptr_on_dll, dest_index, element);
    return insert_after_wp_status;
}

// NOTE - это удаление по логическому индексу
// ->
potential_error delete_on_wp_logical(double_linked_list* ptr_on_dll, LIST_SIZE_TYPE wished_index) {
    potential_error basic_dll_verify_status = basic_verify(ptr_on_dll, wished_index, DELETE);
    if (basic_dll_verify_status != OK) { return basic_dll_verify_status; }

    LIST_SIZE_TYPE* ptr_on_next = ptr_on_dll->next_index;
    LIST_SIZE_TYPE  dest_index = 0;

    for (LIST_SIZE_TYPE i = 0; i < wished_index; i++) {
        dest_index = ptr_on_next[dest_index];
    }
    
    potential_error validate_dest_justincase = basic_verify(ptr_on_dll, dest_index, DELETE);
    if (validate_dest_justincase != OK) { return validate_dest_justincase; }

    // TODO - обернуть в функцию

    potential_error delete_on_wp_status = delete_on_wp(ptr_on_dll, dest_index);
    return delete_on_wp_status;
}

potential_error basic_verify(double_linked_list* ptr_on_dll, LIST_SIZE_TYPE wished_index, func_flag func_called_from) {
    if (ptr_on_dll == NULL)                                             { return NULL_PTR; }            // тут всё понятно - пустой указатель
    if (ptr_on_dll->free > SIZE_OF_LIST - 1)                            { return FIRST_FREE_OVERFLOW; } // индекс первого свободного элемента не может превышать 255
    if (wished_index < 0 || wished_index >= SIZE_OF_LIST)               { return BAD_INDEX; }           // wished_index ни в какой функции не может быть < 0 и > 255
    if (func_called_from == INSERT && ptr_on_dll->free == NO_MORE_FREE) { return DLL_TOO_BUSY; }        // если мы вызвали вставку но free указывает на технический элемент: свободных элементов просто нет
    if (func_called_from == DELETE && wished_index == 0)                { return BAD_INDEX; }           // что в Logical, что в Physical, physical_index = 0 означает попытку 
                                                                                                        // удалить служебный элемеент. такое нельзя

    if (wished_index != 0 && (ptr_on_dll->previous_index)[wished_index] == FREE_POISON_INDEX)  
    { return BAD_INDEX; }                                                                    // вставку мы осуществляем ПОСЛЕ данного элемента, 
                                                                                             // а удаляем САМ элемент. в случае, если его PREV = FREE_POISON_INDEX, то это означает попытку 
                                                                                             // удалить свободный элемент и записать что-то после свободного элемента
    return OK;
}

potential_error destroy_double_linked_list(double_linked_list** double_linked_list_to_destroy) {
    if (double_linked_list_to_destroy == NULL || *double_linked_list_to_destroy == NULL) { return NULL_PTR; }

    // все связи должны быть разрушены next, prev
    // все элементы имеют значение poison_value
    // сам указатель должен быть освобожден и указывать на POISON_PTR 

    LIST_SIZE_TYPE* ptr_on_prev = (*double_linked_list_to_destroy)->previous_index;
    LIST_SIZE_TYPE* ptr_on_next = (*double_linked_list_to_destroy)->next_index;
    NODE_DATA_TYPE* ptr_on_data = (*double_linked_list_to_destroy)->data;

    for (LIST_SIZE_TYPE i = 0; i < SIZE_OF_LIST; i++) {
        ptr_on_data[i] = FREE_POISON_VALUE;
        ptr_on_next[i] = FREE_POISON_INDEX;
        ptr_on_prev[i] = FREE_POISON_INDEX;
    }

    free(*double_linked_list_to_destroy);
    *double_linked_list_to_destroy = PTR_POISON;

    return OK;
}

potential_error console_basic_dump(double_linked_list* ptr_on_dll) {
    return OK;
}

potential_error export_to_dot(double_linked_list* ptr_on_dll, const char* dot_filename) {
    FILE* file_pointer = fopen(dot_filename, "w");
    if (file_pointer == NULL) {
        printf("Не удалось открыть файл\n");

        return FILE_NOT_OPENNED;
    }

    fprintf(file_pointer, "digraph double_linked_list {\n");
    fprintf(file_pointer, "\trankdir=LR;\n\tsplines=polyline;\n\tbgcolor=\"#D3D3D3\"");
    fprintf(file_pointer, "\tnode [shape=record,\n\tstyle=\"rounded, filled\",\n\tfillcolor=\"#497f4c\",\n\tcolor=\"#355E3B\",\n\tfontcolor=\"#D3D3D3\"];\n\n");

    // REVIEW - под вопросом!

    fprintf(file_pointer, "\tnull_left [label=\"Technical node, everyone who IS free, points on me (prev index)\", shape=record, color = \"#a79a36\", fillcolor = \"#998d31\"];\n");
    fprintf(file_pointer, "\tnull_right [label=\"No more free nodes!\n(next index)\", shape=record, color = \"#a79a36\", fillcolor = \"#998d31\"];\n\n");

    // наш узел - это вертикальный столбец из data[k], next_index[k], prev_index[k]
    // node его можно назвать образно гаваря
    
    for (LIST_SIZE_TYPE i = 0; i < SIZE_OF_LIST; i++) {
        if (i == 0) {
            fprintf(file_pointer, "\tnode_%u [label=\"<data> data = %lf | <ram_index> ram_index = %u | { <prev> prev = %u | <next> next = %u }\", color = \"#b63e3e\", fillcolor = \"#ff6b6b\"];\n", 
                    i, (ptr_on_dll->data)[i], i, (ptr_on_dll->previous_index)[i], (ptr_on_dll->next_index)[i]);
        }

        else if ((ptr_on_dll->previous_index)[i] != FREE_POISON_INDEX && (ptr_on_dll->previous_index[i]) == 0) {
            fprintf(file_pointer, "\tnode_%u [label=\"<data> data = %lf | <ram_index> ram_index = %u | { <prev> prev = %u | <next> next = %u }\", color = \"#ae5d01\", fillcolor = \"#d97400\"];\n", 
                    i, (ptr_on_dll->data)[i], i, (ptr_on_dll->previous_index)[i], (ptr_on_dll->next_index)[i]);
        }

        else if ((ptr_on_dll->previous_index)[i] != FREE_POISON_INDEX && (ptr_on_dll->next_index[i]) != 0) {
            fprintf(file_pointer, "\tnode_%u [label=\"<data> data = %lf | <ram_index> ram_index = %u | { <prev> prev = %u | <next> next = %u }\"];\n", 
                    i, (ptr_on_dll->data)[i], i, (ptr_on_dll->previous_index)[i], (ptr_on_dll->next_index)[i]);
        }

        else if ((ptr_on_dll->previous_index)[i] != FREE_POISON_INDEX && (ptr_on_dll->next_index[i]) == 0) {
            fprintf(file_pointer, "\tnode_%u [label=\"<data> data = %lf | <ram_index> ram_index = %u | { <prev> prev = %u | <next> next = %u }\", color = \"#7c2b63\", fillcolor = \"#9a3d76\"];\n", 
                    i, (ptr_on_dll->data)[i], i, (ptr_on_dll->previous_index)[i], (ptr_on_dll->next_index)[i]);
        }

        else if ((ptr_on_dll->previous_index)[i] == FREE_POISON_INDEX && (ptr_on_dll->next_index)[i] == NO_MORE_FREE) {
            fprintf(file_pointer, "\tnode_%u [label=\"<data> data = %lf | <ram_index> ram_index = %u | { <prev> prev = %u | <next> next = %u }\", color = \"#0e3c6e\", fillcolor = \"#0d4b77\"];\n", 
                    i, (ptr_on_dll->data)[i], i, (ptr_on_dll->previous_index)[i], (ptr_on_dll->next_index)[i]);
        }

        else if ((ptr_on_dll->previous_index)[i] == FREE_POISON_INDEX && (ptr_on_dll->next_index)[i] != NO_MORE_FREE) {
            fprintf(file_pointer, "\tnode_%u [label=\"<data> data = %lf | <ram_index> ram_index = %u | { <prev> prev = %u | <next> next = %u }\", color = \"#245782\", fillcolor = \"#2e7eb7\"];\n", 
                    i, (ptr_on_dll->data)[i], i, (ptr_on_dll->previous_index)[i], (ptr_on_dll->next_index)[i]);
        }

        if ((ptr_on_dll->next_index)[i] != NO_MORE_FREE) {
            fprintf(file_pointer, "\tnode_%u:next -> node_%u:prev [color=blue];\n", i, (ptr_on_dll->next_index)[i]);
        } 
        
        else {
            fprintf(file_pointer, "\tnode_%u:next -> null_right [color=blue];\n", i);
        }

        if ((ptr_on_dll->previous_index[i]) != FREE_POISON_INDEX) {
            fprintf(file_pointer, "\tnode_%u:prev -> node_%u:next [color=red, style=dashed];\n", i, (ptr_on_dll->previous_index)[i]);
        }
        
        else {
            fprintf(file_pointer, "\tnode_%u:prev -> null_left [color=blue]\n", i);
        }
    }

    fprintf(file_pointer, "}\n");
    fclose(file_pointer);

    return OK;
}

int build_svg(const char* dot_file, char* svg_name) {
    static int counter = 0;

    mkdir(LOG_DIRNAME, 0777);

    time_t now             = time(NULL);
    struct tm* time_struct = localtime(&now);

    char time_buffer[32];
    strftime(time_buffer, sizeof(time_buffer), "%Y%m%d_%H%M%S", time_struct);

    snprintf(svg_name, MAX_SVG_NAMESIZE, "dll_dump_%s_%d.svg", time_buffer, counter++);

    char terminal_line[512];
    snprintf(terminal_line, sizeof(terminal_line), "dot -Tsvg \"%s\" -o \"%s/%s\"", 
             dot_file, LOG_DIRNAME, svg_name);

    return system(terminal_line);
}

potential_error fill_table_rows(FILE* file_pointer, double_linked_list ptr_on_dll) {
    for (LIST_SIZE_TYPE i = 0; i < SIZE_OF_LIST; i++) {
        if (i == 0) {
           fprintf(file_pointer, "\t\t\t<tr class= \"service\">\n\t\t\t\t<td>%u</td>\n\t\t\t\t<td>%u</td>\n\t\t\t\t<td>%u</td>\n\t\t\t\t<td>%s</td>\n\t\t\t</tr>\n", i, (ptr_on_dll.previous_index)[i], (ptr_on_dll.next_index)[i], "SERVICE");
        }

        else if ((ptr_on_dll.previous_index)[i] != FREE_POISON_INDEX && (ptr_on_dll.next_index[i]) == 0) {
            fprintf(file_pointer, "\t\t\t<tr class= \"last\">\n\t\t\t\t<td>%u</td>\n\t\t\t\t<td>%u</td>\n\t\t\t\t<td>%u</td>\n\t\t\t\t<td>%s</td>\n\t\t\t</tr>\n", i, (ptr_on_dll.previous_index)[i], (ptr_on_dll.next_index)[i], "TAIL");
        }

        else if ((ptr_on_dll.previous_index)[i] != FREE_POISON_INDEX && (ptr_on_dll.previous_index[i]) == 0) {
            fprintf(file_pointer, "\t\t\t<tr class= \"listhead\">\n\t\t\t\t<td>%u</td>\n\t\t\t\t<td>%u</td>\n\t\t\t\t<td>%u</td>\n\t\t\t\t<td>%s</td>\n\t\t\t</tr>\n", i, (ptr_on_dll.previous_index)[i], (ptr_on_dll.next_index)[i], "HEAD");
        }

        else if ((ptr_on_dll.previous_index)[i] != FREE_POISON_INDEX && (ptr_on_dll.next_index[i]) != 0) {
            fprintf(file_pointer, "\t\t\t<tr class= \"default\">\n\t\t\t\t<td>%u</td>\n\t\t\t\t<td>%u</td>\n\t\t\t\t<td>%u</td>\n\t\t\t\t<td>%s</td>\n\t\t\t</tr>\n", i, (ptr_on_dll.previous_index)[i], (ptr_on_dll.next_index)[i], "IN WORK");
        }

        else if ((ptr_on_dll.previous_index)[i] == FREE_POISON_INDEX && (ptr_on_dll.next_index)[i] == NO_MORE_FREE) {
            fprintf(file_pointer, "\t\t\t<tr class= \"last_free\">\n\t\t\t\t<td>%u</td>\n\t\t\t\t<td>%u</td>\n\t\t\t\t<td>%u</td>\n\t\t\t\t<td>%s</td>\n\t\t\t</tr>\n", i, (ptr_on_dll.previous_index)[i], (ptr_on_dll.next_index)[i], "LAST FREE");
        }

        else if ((ptr_on_dll.previous_index)[i] == FREE_POISON_INDEX && (ptr_on_dll.next_index)[i] != NO_MORE_FREE) {
            fprintf(file_pointer, "\t\t\t<tr class= \"free\">\n\t\t\t\t<td>%u</td>\n\t\t\t\t<td>%u</td>\n\t\t\t\t<td>%u</td>\n\t\t\t\t<td>%s</td>\n\t\t\t</tr>\n", i, (ptr_on_dll.previous_index)[i], (ptr_on_dll.next_index)[i], "FREE");
        }
    }

    return OK;
}

potential_error make_html(const char* filename, const char* svg_path, const char* svg_name, double_linked_list ptr_on_dll) {
    static int dump_counter = 0;

    FILE* file_pointer = NULL;
    if (dump_counter == 0) { file_pointer = fopen(filename, "w"); }
    else                   { file_pointer = fopen(filename, "a"); }
    
    if (file_pointer == NULL) { return FILE_NOT_OPENNED; }

    if (dump_counter == 0) {
        fprintf(file_pointer,
            "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n\t<meta charset=\"UTF-8\">\n"
            "\t<title>List of dumps</title>\n"
            "\t<link rel=\"stylesheet\" href=\"%s\">\n"
            "</head>\n\n<body>\n", CSS_FILENAME);
    }

    fprintf(file_pointer, "\t<div class=\"dump\">\n\t\t<h3 class = \"dump_h3\">Dump number %d</h3>\n", dump_counter);
    fprintf(file_pointer, "\t\t<table class=\"dump_table\">\n\t\t\t<tr class = \"tr_header\">\n\t\t\t\t<td><b>Ram Index</b></td>\n\t\t\t\t<td><b>Previous</b></td>\n\t\t\t\t<td><b>Next</b></td>\n\t\t\t\t<td><b>Status</b></td>\n\t\t\t</tr>\n");
    
    potential_error fill_table_rows_status = fill_table_rows(file_pointer, ptr_on_dll);
    if (fill_table_rows_status != OK) { return fill_table_rows_status; }
    
    fprintf(file_pointer, "\t\t</table>\n");
    fprintf(file_pointer, "\t\t<img src=\"%s/%s\" alt=\"Dump %d\" width=\"1440\" height=\"480\">\n", svg_path, svg_name, dump_counter);
    fprintf(file_pointer, "\t</div>\n");

    fclose(file_pointer);
    dump_counter++;

    return OK;
}
// TODO

/*
    1) генерация HTML файла с дампом.
    при этом дамп идёт друг за другом, то есть дополняет друг друга (svg) записывается вниз
    2) автогенерация svg с уникальным названием svg-шки
    3) таблица
*/