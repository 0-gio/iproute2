/* SPDX-License-Identifier: GPL-2.0 */

#include <stdio.h>
#include <stdlib.h>
#include "utils.h"
#include "tc_util.h"
#include <linux/offload/sch_grx_prio.h>

#define QOS_HW_BANDS_NUM 8

static void explain(void)
{
	fprintf(stderr, "Usage: ... grx_prio (priomap P1 P2...)\n"
			"Indices P1 to P16 represent the priorities 0 to 15.\n"
			"Default priomap: 6 1 2 3 4 5 6 7 8 8 8 8 8 8 8 8\n");
}

static int grx_prio_parse_opt(struct qdisc_util *qu, int argc, char **argv,
			      struct nlmsghdr *n)
{
	struct tc_grx_prio_qopt opt = {{7, 1, 2, 3, 4, 5, 6, 7, 8, 8, 8, 8, 8, 8, 8, 8 }};
	struct rtattr *nest;
	int pmap_mode = 0, idx = 0;

	while (argc > 0) {
		if (matches(*argv, "priomap") == 0) {
			if (pmap_mode) {
				fprintf(stderr, "Error: duplicate priomap\n");
				return -1;
			}
			pmap_mode = 1;
		} else if (matches(*argv, "help") == 0) {
			explain();
			return -1;
		} else {
			unsigned int band;

			if (!pmap_mode) {
				fprintf(stderr, "What is \"%s\"?\n", *argv);
				explain();
				return -1;
			}
			if (get_unsigned(&band, *argv, 10)) {
				fprintf(stderr, "Illegal \"priomap\" element\n");
				return -1;
			}
			if (band > QOS_HW_BANDS_NUM) {
				fprintf(stderr, "\"priomap\" element is out of bands\n");
				return -1;
			}
			if (idx > TC_PRIO_MAX) {
				fprintf(stderr, "\"priomap\" index > TC_PRIO_MAX=%u\n", TC_PRIO_MAX);
				return -1;
			}
			opt.priomap[idx++] = band;
		}
		argc--; argv++;
	}

	nest = addattr_nest_compat(n, 1024, TCA_OPTIONS, &opt, sizeof(opt));
	addattr_nest_compat_end(n, nest);

	return 0;
}

static int grx_prio_print_opt(struct qdisc_util *qu, FILE *f, struct rtattr *opt)
{
	struct tc_grx_prio_qopt *qopt;
	struct rtattr *tb[TCA_PRIO_MAX+1];
	int i;

	if (opt == NULL)
		return 0;

	if (RTA_PAYLOAD(opt) < sizeof(struct tc_grx_prio_qopt))
		return -1;

	if (parse_rtattr_nested_compat(tb, TCA_PRIO_MAX, opt, qopt,
					sizeof(*qopt)))
		return -1;

	fprintf(f, "bands: 1 2 3 4 5 6 7 8, priomap:");
	for (i = 0; i <= TC_PRIO_MAX; i++)
		fprintf(f, " %d", qopt->priomap[i]);

	return 0;
}

struct qdisc_util grx_prio_qdisc_util = {
	.id		= "grx_prio",
	.parse_qopt	= grx_prio_parse_opt,
	.print_qopt	= grx_prio_print_opt,
};
