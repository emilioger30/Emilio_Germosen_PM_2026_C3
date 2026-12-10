#ifndef REPORTS_H
#define REPORTS_H

#include "models.h"

void reports_menu(AppContext *ctx);
void show_loan_status_report(const AppContext *ctx, int loan_id);

#endif /* REPORTS_H */
