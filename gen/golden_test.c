/* Altin vektor sinamasi: uretilen politika C kodunu contract/golden_*.txt ile karsilastirir.
 * Derleme (gen/check_c.py yapar): gcc -O2 -std=c99 -Wall -I sw -I gen/out -include <base>.h gen/golden_test.c gen/out/<base>.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "kullanim: %s golden.txt\n", argv[0]); return 2; }
    FILE *f = fopen(argv[1], "r");
    if (!f) { perror(argv[1]); return 2; }
    char line[4096];
    long n = 0, bad = 0;
    while (fgets(line, sizeof line, f)) {
        if (line[0] == '#' || line[0] == '\n') continue;
        uint32_t in[POLICY_W];
        int want_s[POLICY_A], want_a, s[POLICY_A];
        char *p = line;
        for (int w = 0; w < POLICY_W; w++) in[w] = (uint32_t)strtoul(p, &p, 16);
        p = strchr(p, '|') + 1;
        for (int k = 0; k < POLICY_A; k++) want_s[k] = (int)strtol(p, &p, 10);
        p = strchr(p, '|') + 1;
        want_a = (int)strtol(p, &p, 10);
        policy_scores(in, s);
        int a = policy(in), ok = (a == want_a);
        for (int k = 0; k < POLICY_A; k++) ok &= (s[k] == want_s[k]);
        if (!ok && bad++ < 5) fprintf(stderr, "HATA satir %ld: eylem %d (beklenen %d)\n", n + 1, a, want_a);
        n++;
    }
    fclose(f);
    printf("%s: %ld vektor, %ld hata\n", POLICY_NET_ID, n, bad);
    return bad != 0 || n == 0;
}
