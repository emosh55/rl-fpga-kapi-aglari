/* Otomatik uretildi: gen/gen_klasik_neon.py. Sira gen/out/klasik/klasik_table.h ile ayni. */
#ifndef NEON_TABLE_H
#define NEON_TABLE_H
#include "k0_neon.h"
#include "k1_neon.h"
#include "k2_neon.h"
#include "k3_neon.h"
static int (*const kn_neon[4])(const float *) = {k0_policy_neon, k1_policy_neon, k2_policy_neon, k3_policy_neon};
#endif
