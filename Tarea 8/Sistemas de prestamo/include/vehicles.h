#ifndef VEHICLES_H
#define VEHICLES_H

#include "models.h"

void vehicles_menu(AppContext *ctx);
Vehicle *find_vehicle_by_id(Vehicle *head, int id);
void list_vehicles(Vehicle *head);
int vehicle_exists(Vehicle *head, int id);

#endif /* VEHICLES_H */
