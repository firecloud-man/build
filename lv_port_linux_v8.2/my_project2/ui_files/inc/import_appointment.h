

#ifndef __IMPORT_APPOINTMENT_H
#define __IMPORT_APPOINTMENT_H

#include "../inc/store_appointment.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

int import_appointments_from_file(const char *filename);

#endif // __IMPORT_APPOINTMENT_H