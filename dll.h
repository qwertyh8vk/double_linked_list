#include <stdio.h>
#include <assert.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdint.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>

#define TECHNICAL            1488
#define FREE_POISON_VALUE    1337
#define FREE_POISON_INDEX    6969
#define PTR_POISON           (double_linked_list *)0x111010DEC
#define NO_MORE_FREE         5252

#define MAX_SVG_NAMESIZE     64

#define RED	    "\033[31m"	
#define GREEN	"\033[32m"	
#define YELLOW	"\033[33m"	
#define BLUE	"\033[34m"
#define CYAN 	"\033[36m"	
#define RESET	"\033[0m"

#define FPRINTF_MACROS(class, CLASS) \
fprintf(file_pointer, "\t\t\t<tr class= \"" #class "\">\n\t\t\t\t<td>%u</td>\n\t\t\t\t<td>%u</td>\n\t\t\t\t<td>%u</td>\n\t\t\t\t<td>%s</td>\n\t\t\t</tr>\n", i, (ptr_on_dll.previous_index)[i], (ptr_on_dll.next_index)[i], #CLASS);

typedef struct       node node;
typedef double       NODE_DATA_TYPE;
typedef unsigned int LIST_SIZE_TYPE;

const LIST_SIZE_TYPE SIZE_OF_LIST = 12;

#define HTML_FILENAME "dump.html"
#define CSS_FILENAME  "dumpstyle.css"
#define LOG_DIRNAME   "dump_logs"

struct double_linked_list {

    LIST_SIZE_TYPE  previous_index[SIZE_OF_LIST];
    LIST_SIZE_TYPE  next_index[SIZE_OF_LIST];

    NODE_DATA_TYPE  data[SIZE_OF_LIST];

    LIST_SIZE_TYPE  free;
    LIST_SIZE_TYPE  size;

};

enum potential_error  {
    OK                     = 0,
    REALLOC_FAILED         = 1,
    BAD_INDEX              = 2,
    DLL_TOO_BUSY           = 3,
    NULL_PTR               = 4,
    FIRST_FREE_OVERFLOW    = 5,
    FILE_NOT_OPENNED       = 6,
}; 

enum func_flag {
    DELETE = 1,
    INSERT = 2,
};

potential_error set_default_settings(double_linked_list*  ptr_on_dll); // инициализация списка

potential_error insert_in_beginning(double_linked_list* ptr_on_dll, NODE_DATA_TYPE element); // вставка в самое начало
potential_error insert_in_end(double_linked_list* ptr_on_dll, NODE_DATA_TYPE element); // вставка в самый конец

potential_error insert_after_wp(double_linked_list* ptr_on_dll, LIST_SIZE_TYPE wished_index, NODE_DATA_TYPE element); // вставка ПОСЛЕ введенного индекса
potential_error delete_on_wp(double_linked_list* ptr_on_dll, LIST_SIZE_TYPE wished_index); // удаление ПО введеному индексу

potential_error insert_after_wp_logical(double_linked_list* ptr_on_dll, LIST_SIZE_TYPE wished_index, NODE_DATA_TYPE element); // вставка ПОСЛЕ введенного ЛОГИЧЕСКОГО индекса
potential_error delete_on_wp_logical(double_linked_list* ptr_on_dll, LIST_SIZE_TYPE wished_index); // удаление по введеному ЛОГИЧЕСКОМУ индексу

potential_error basic_verify(double_linked_list* ptr_on_dll, LIST_SIZE_TYPE wished_index, func_flag func_called_from); // проверки по всем функциям 

potential_error destroy_double_linked_list(double_linked_list** double_linked_list_to_destroy); // разрушение списка

potential_error console_basic_dump(double_linked_list* ptr_on_dll);
potential_error export_to_dot(double_linked_list* ptr_on_dll, const char* dot_filename);

int             build_svg(const char* dot_file, char* svg_name);
potential_error make_html(const char* filename, const char* svg_path, const char* svg_name, double_linked_list ptr_on_dll);
potential_error fill_table_rows(FILE* file_pointer, double_linked_list ptr_on_dll);

// NOTE -  написать функцию pop_value_on_wp которая выдает значение по wished position
