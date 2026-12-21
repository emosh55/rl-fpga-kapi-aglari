/* Otomatik uretildi: gen/gen_klasik_neon.py. Sira gen/out/klasik/klasik_table.h ile ayni. */
#ifndef NEON_TABLE_H
#define NEON_TABLE_H
#include "k0_neon.h"
#include "k1_neon.h"
#include "k2_neon.h"
#include "k3_neon.h"
#include "k4_neon.h"
#include "k5_neon.h"
#include "k6_neon.h"
#include "k7_neon.h"
#include "k8_neon.h"
#include "k9_neon.h"
#include "k10_neon.h"
#include "k11_neon.h"
#include "k12_neon.h"
#include "k13_neon.h"
#include "k14_neon.h"
#include "k15_neon.h"
static int (*const kn_neon[16])(const float *) = {k0_policy_neon, k1_policy_neon, k2_policy_neon, k3_policy_neon, k4_policy_neon, k5_policy_neon, k6_policy_neon, k7_policy_neon, k8_policy_neon, k9_policy_neon, k10_policy_neon, k11_policy_neon, k12_policy_neon, k13_policy_neon, k14_policy_neon, k15_policy_neon};
#endif
