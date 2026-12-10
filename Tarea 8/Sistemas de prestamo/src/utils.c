#include "utils.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

void init_context(AppContext *ctx) {
    if (ctx == NULL) return;
    ctx->vehicles = NULL;
    ctx->clients = NULL;
    ctx->loans = NULL;
    ctx->monthly_payments = NULL;
    ctx->extra_payments = NULL;
    ctx->next_vehicle_id = 1;
    ctx->next_client_id = 1;
    ctx->next_loan_id = 1;
    ctx->next_monthly_payment_id = 1;
    ctx->next_extra_payment_id = 1;
}

static void free_vehicles(Vehicle *head) {
    while (head != NULL) {
        Vehicle *next = head->next;
        free(head);
        head = next;
    }
}

static void free_clients(Client *head) {
    while (head != NULL) {
        Client *next = head->next;
        free(head);
        head = next;
    }
}

static void free_loans(Loan *head) {
    while (head != NULL) {
        Loan *next = head->next;
        free(head);
        head = next;
    }
}

static void free_monthly_payments(MonthlyPayment *head) {
    while (head != NULL) {
        MonthlyPayment *next = head->next;
        free(head);
        head = next;
    }
}

static void free_extra_payments(ExtraPayment *head) {
    while (head != NULL) {
        ExtraPayment *next = head->next;
        free(head);
        head = next;
    }
}

void free_context(AppContext *ctx) {
    if (ctx == NULL) return;
    free_vehicles(ctx->vehicles);
    free_clients(ctx->clients);
    free_loans(ctx->loans);
    free_monthly_payments(ctx->monthly_payments);
    free_extra_payments(ctx->extra_payments);
    ctx->vehicles = NULL;
    ctx->clients = NULL;
    ctx->loans = NULL;
    ctx->monthly_payments = NULL;
    ctx->extra_payments = NULL;
}

void trim_newline(char *str) {
    size_t len;
    if (str == NULL) return;
    len = strlen(str);
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r')) {
        str[len - 1] = '\0';
        len--;
    }
}

void safe_copy(char *dest, size_t dest_size, const char *src) {
    if (dest == NULL || dest_size == 0) return;
    if (src == NULL) {
        dest[0] = '\0';
        return;
    }
    strncpy(dest, src, dest_size - 1);
    dest[dest_size - 1] = '\0';
}

int read_line(char *buffer, size_t size) {
    if (buffer == NULL || size == 0) return 0;
    if (fgets(buffer, (int)size, stdin) == NULL) {
        buffer[0] = '\0';
        return 0;
    }
    /* If input was longer than buffer, clear remaining chars */
    if (strchr(buffer, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
            /* discard */
        }
    }
    trim_newline(buffer);
    return 1;
}

void clear_input_buffer(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        /* discard */
    }
}

int read_int(const char *prompt, int *out) {
    char buffer[100];
    char *endptr;
    long value;

    if (prompt != NULL) {
        printf("%s", prompt);
    }
    if (!read_line(buffer, sizeof(buffer))) return 0;
    if (buffer[0] == '\0') return 0;

    errno = 0;
    value = strtol(buffer, &endptr, 10);
    while (isspace((unsigned char)*endptr)) endptr++;
    if (errno == ERANGE || endptr == buffer || *endptr != '\0' ||
        value < INT_MIN || value > INT_MAX || out == NULL) return 0;
    *out = (int)value;
    return 1;
}

int read_double(const char *prompt, double *out) {
    char buffer[100];
    char *endptr;
    double value;

    if (prompt != NULL) {
        printf("%s", prompt);
    }
    if (!read_line(buffer, sizeof(buffer))) return 0;
    if (buffer[0] == '\0') return 0;

    errno = 0;
    value = strtod(buffer, &endptr);
    while (isspace((unsigned char)*endptr)) endptr++;
    if (errno == ERANGE || endptr == buffer || *endptr != '\0' ||
        !isfinite(value) || out == NULL) return 0;
    *out = value;
    return 1;
}

int read_string(const char *prompt, char *buffer, size_t size) {
    if (prompt != NULL) {
        printf("%s", prompt);
    }
    if (!read_line(buffer, size)) return 0;
    if (buffer[0] == '\0') return 0;
    return 1;
}

int is_valid_date(const char *date) {
    int y, m, d;
    if (date == NULL) return 0;
    if (strlen(date) != 10) return 0;
    if (date[4] != '-' || date[7] != '-') return 0;
    for (int i = 0; i < 10; i++) {
        if (i == 4 || i == 7) continue;
        if (!isdigit((unsigned char)date[i])) return 0;
    }
    if (sscanf(date, "%d-%d-%d", &y, &m, &d) != 3) return 0;
    if (y < 1900 || y > 2100) return 0;
    if (m < 1 || m > 12) return 0;
    if (d < 1 || d > 31) return 0;
    /* Basic month/day validation */
    if ((m == 4 || m == 6 || m == 9 || m == 11) && d > 30) return 0;
    if (m == 2) {
        int leap = ((y % 4 == 0 && y % 100 != 0) || (y % 400 == 0));
        if (d > (leap ? 29 : 28)) return 0;
    }
    return 1;
}

int read_date(const char *prompt, char *buffer, size_t size) {
    char temp[64];
    if (prompt != NULL) {
        printf("%s", prompt);
    }
    if (!read_line(temp, sizeof(temp))) return 0;
    if (!is_valid_date(temp)) return 0;
    safe_copy(buffer, size, temp);
    return 1;
}

int compare_dates(const char *d1, const char *d2) {
    /* Both YYYY-MM-DD, lexical compare works */
    int cmp;
    if (d1 == NULL || d2 == NULL) return 0;
    cmp = strcmp(d1, d2);
    if (cmp < 0) return -1;
    if (cmp > 0) return 1;
    return 0;
}

void get_today(char *buffer, size_t size) {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    if (t == NULL) {
        safe_copy(buffer, size, "2026-01-01");
        return;
    }
    strftime(buffer, size, "%Y-%m-%d", t);
}

static int days_in_month(int year, int month) {
    switch (month) {
        case 1: case 3: case 5: case 7: case 8: case 10: case 12: return 31;
        case 4: case 6: case 9: case 11: return 30;
        case 2: {
            int leap = ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0));
            return leap ? 29 : 28;
        }
        default: return 30;
    }
}

void add_months_to_date(const char *start_date, int months_to_add, char *out, size_t out_size) {
    int y = 0, m = 0, d = 0;
    int total_months;
    int max_day;
    if (out == NULL || out_size == 0) return;
    if (!is_valid_date(start_date)) {
        safe_copy(out, out_size, start_date ? start_date : "");
        return;
    }
    sscanf(start_date, "%d-%d-%d", &y, &m, &d);
    total_months = (y * 12 + (m - 1)) + months_to_add;
    y = total_months / 12;
    m = (total_months % 12) + 1;
    max_day = days_in_month(y, m);
    if (d > max_day) d = max_day;
    snprintf(out, out_size, "%04d-%02d-%02d", y, m, d);
}

const char *month_name_from_date(const char *date) {
    static const char *names[] = {
        "Enero", "Febrero", "Marzo", "Abril", "Mayo", "Junio",
        "Julio", "Agosto", "Septiembre", "Octubre", "Noviembre", "Diciembre"
    };
    int y = 0, m = 0, d = 0;
    if (!is_valid_date(date)) return "Mes";
    sscanf(date, "%d-%d-%d", &y, &m, &d);
    (void)y;
    (void)d;
    if (m < 1 || m > 12) return "Mes";
    return names[m - 1];
}

const char *payment_status_text(PaymentStatus status) {
    switch (status) {
        case PAYMENT_PAID: return "PAGADO";
        case PAYMENT_LATE: return "ATRASADO";
        case PAYMENT_PENDING:
        default: return "PENDIENTE";
    }
}

char *str_duplicate(const char *src) {
    char *copy;
    size_t len;
    if (src == NULL) return NULL;
    len = strlen(src) + 1;
    copy = (char *)malloc(len);
    if (copy == NULL) return NULL;
    memcpy(copy, src, len);
    return copy;
}

void pause_console(void) {
    printf("\nPresione Enter para continuar...");
    fflush(stdout);
    {
        int ch = getchar();
        if (ch == EOF) return;
        if (ch != '\n') {
            clear_input_buffer();
        }
    }
}
