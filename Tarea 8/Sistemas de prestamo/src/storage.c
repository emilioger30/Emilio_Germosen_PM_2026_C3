#include "storage.h"
#include "utils.h"

#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#define MAKE_DIR(path) _mkdir(path)
#else
#define MAKE_DIR(path) mkdir(path, 0777)
#endif

static int ensure_data_dir(const char *dir) {
    struct stat st;
    if (dir == NULL || dir[0] == '\0') return 0;
    if (stat(dir, &st) == 0) return S_ISDIR(st.st_mode);
    if (MAKE_DIR(dir) == 0) return 1;
    return stat(dir, &st) == 0 && S_ISDIR(st.st_mode);
}

static int save_list(const char *dir, const char *name, const void *head, size_t size, size_t next_offset) {
    char path[512];
    FILE *f;
    const char *node = (const char *)head;
    if (!ensure_data_dir(dir)) return 0;
    if (snprintf(path, sizeof(path), "%s/%s", dir, name) >= (int)sizeof(path)) return 0;
    f = fopen(path, "wb");
    if (!f) return 0;
    while (node) {
        void *next = NULL;
        memcpy(&next, node + next_offset, sizeof(next));
        if (fwrite(node, size, 1, f) != 1) { fclose(f); return 0; }
        node = (const char *)next;
    }
    return fclose(f) == 0;
}

static void *load_list(const char *dir, const char *name, size_t size, size_t next_offset) {
    char path[512];
    FILE *f;
    void *head = NULL;
    void **tail = &head;
    if (snprintf(path, sizeof(path), "%s/%s", dir, name) >= (int)sizeof(path)) return NULL;
    f = fopen(path, "rb");
    if (!f) return NULL;
    for (;;) {
        char *node = (char *)calloc(1, size);
        if (!node) break;
        if (fread(node, size, 1, f) != 1) { free(node); break; }
        memset(node + next_offset, 0, sizeof(void *));
        *tail = node;
        tail = (void **)(node + next_offset);
    }
    fclose(f);
    return head;
}

int save_vehicles(const AppContext *ctx, const char *dir) {
    return ctx && save_list(dir, "vehicles.dat", ctx->vehicles, sizeof(Vehicle), offsetof(Vehicle, next));
}
int save_clients(const AppContext *ctx, const char *dir) {
    return ctx && save_list(dir, "clients.dat", ctx->clients, sizeof(Client), offsetof(Client, next));
}
int save_loans(const AppContext *ctx, const char *dir) {
    return ctx && save_list(dir, "loans.dat", ctx->loans, sizeof(Loan), offsetof(Loan, next));
}
int save_monthly_payments(const AppContext *ctx, const char *dir) {
    return ctx && save_list(dir, "monthly_payments.dat", ctx->monthly_payments, sizeof(MonthlyPayment), offsetof(MonthlyPayment, next));
}
int save_extra_payments(const AppContext *ctx, const char *dir) {
    return ctx && save_list(dir, "extra_payments.dat", ctx->extra_payments, sizeof(ExtraPayment), offsetof(ExtraPayment, next));
}

int save_all_data(const AppContext *ctx, const char *dir) {
    int ok = 1;
    if (!ctx) return 0;
    ok &= save_vehicles(ctx, dir);
    ok &= save_clients(ctx, dir);
    ok &= save_loans(ctx, dir);
    ok &= save_monthly_payments(ctx, dir);
    ok &= save_extra_payments(ctx, dir);
    return ok;
}

static int max_id_vehicle(const Vehicle *p) { int m=0; while(p){if(p->id>m)m=p->id;p=p->next;} return m; }
static int max_id_client(const Client *p) { int m=0; while(p){if(p->id>m)m=p->id;p=p->next;} return m; }
static int max_id_loan(const Loan *p) { int m=0; while(p){if(p->id>m)m=p->id;p=p->next;} return m; }
static int max_id_monthly(const MonthlyPayment *p) { int m=0; while(p){if(p->id>m)m=p->id;p=p->next;} return m; }
static int max_id_extra(const ExtraPayment *p) { int m=0; while(p){if(p->id>m)m=p->id;p=p->next;} return m; }

int load_all_data(AppContext *ctx, const char *dir) {
    struct stat st;
    if (!ctx || !dir) return 0;
    if (stat(dir, &st) != 0) return ensure_data_dir(dir);
    ctx->vehicles = (Vehicle *)load_list(dir, "vehicles.dat", sizeof(Vehicle), offsetof(Vehicle, next));
    ctx->clients = (Client *)load_list(dir, "clients.dat", sizeof(Client), offsetof(Client, next));
    ctx->loans = (Loan *)load_list(dir, "loans.dat", sizeof(Loan), offsetof(Loan, next));
    ctx->monthly_payments = (MonthlyPayment *)load_list(dir, "monthly_payments.dat", sizeof(MonthlyPayment), offsetof(MonthlyPayment, next));
    ctx->extra_payments = (ExtraPayment *)load_list(dir, "extra_payments.dat", sizeof(ExtraPayment), offsetof(ExtraPayment, next));
    ctx->next_vehicle_id = max_id_vehicle(ctx->vehicles) + 1;
    ctx->next_client_id = max_id_client(ctx->clients) + 1;
    ctx->next_loan_id = max_id_loan(ctx->loans) + 1;
    ctx->next_monthly_payment_id = max_id_monthly(ctx->monthly_payments) + 1;
    ctx->next_extra_payment_id = max_id_extra(ctx->extra_payments) + 1;
    if (ctx->next_vehicle_id < 1) ctx->next_vehicle_id = 1;
    if (ctx->next_client_id < 1) ctx->next_client_id = 1;
    if (ctx->next_loan_id < 1) ctx->next_loan_id = 1;
    if (ctx->next_monthly_payment_id < 1) ctx->next_monthly_payment_id = 1;
    if (ctx->next_extra_payment_id < 1) ctx->next_extra_payment_id = 1;
    return 1;
}
