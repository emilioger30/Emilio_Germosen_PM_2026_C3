#ifndef STORAGE_H
#define STORAGE_H

#include "models.h"

int load_all_data(AppContext *ctx, const char *data_dir);
int save_all_data(const AppContext *ctx, const char *data_dir);

int save_vehicles(const AppContext *ctx, const char *data_dir);
int save_clients(const AppContext *ctx, const char *data_dir);
int save_loans(const AppContext *ctx, const char *data_dir);
int save_monthly_payments(const AppContext *ctx, const char *data_dir);
int save_extra_payments(const AppContext *ctx, const char *data_dir);

#endif /* STORAGE_H */
