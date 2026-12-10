#ifndef UTILS_H
#define UTILS_H

#include "models.h"
#include <stddef.h>
#include <stdio.h>

void init_context(AppContext *ctx);
void free_context(AppContext *ctx);

void trim_newline(char *str);
void safe_copy(char *dest, size_t dest_size, const char *src);
int read_line(char *buffer, size_t size);
int read_int(const char *prompt, int *out);
int read_double(const char *prompt, double *out);
int read_string(const char *prompt, char *buffer, size_t size);
int read_date(const char *prompt, char *buffer, size_t size);

int is_valid_date(const char *date); /* YYYY-MM-DD */
int compare_dates(const char *d1, const char *d2); /* -1,0,1 */
void get_today(char *buffer, size_t size);
void add_months_to_date(const char *start_date, int months_to_add, char *out, size_t out_size);
const char *month_name_from_date(const char *date);
const char *payment_status_text(PaymentStatus status);

char *str_duplicate(const char *src);
void pause_console(void);
void clear_input_buffer(void);

#endif /* UTILS_H */
