/* SPDX-License-Identifier: GPL-2.0 */

#include <stdio.h>
#include <stdlib.h>
#include "utils.h"
#include "limits.h"
#include "tc_util.h"
#include <linux/offload/sch_grx_tbf.h>
#include <linux/if_ether.h>

static void explain(void)
{
	fprintf(stderr, "Usage: ... grx_tbf rate BYTES/S burst BYTES\n"
			"           [ peakrate BYTES/S] [ peakburst BYTES ]\n"
			"           limit BYTES [ overhead BYTES ]\n");
}

static void explain1(const char *arg, const char *val)
{
	fprintf(stderr, "grx_tbf: illegal value for \"%s\": \"%s\"\n", arg, val);
}

static int grx_tbf_parse_opt(struct qdisc_util *qu, int argc, char **argv, struct nlmsghdr *n)
{
	int ok = 0;
	struct tc_grx_tbf_qopt opt = {};
	unsigned rate = 0, prate = 0, burst = 0, peakburst = 0, limit = 0;
	signed char overhead = 0;

	while (argc > 0) {
		if (matches(*argv, "limit") == 0) {
			NEXT_ARG();
			if (limit) {
				fprintf(stderr, "grx_tbf: duplicate \"limit\" specification\n");
				return -1;
			}
			if (get_size(&limit, *argv)) {
				explain1("limit", *argv);
				return -1;
			}
			ok++;
		} else if (matches(*argv, "burst") == 0 ) {
			const char *parm_name = *argv;

			NEXT_ARG();
			if (burst) {
				fprintf(stderr, "grx_tbf: duplicate \"buffer/burst/maxburst\" specification\n");
				return -1;
			}
			if (get_size(&burst, *argv) < 0) {
				explain1(parm_name, *argv);
				return -1;
			}
			ok++;
		} else if (strcmp(*argv, "peakburst") == 0) {
			const char *parm_name = *argv;

			NEXT_ARG();
			if (peakburst) {
				fprintf(stderr, "grx_tbf: duplicate \"peakburst\" specification\n");
				return -1;
			}
			if (get_size(&peakburst, *argv) < 0) {
				explain1(parm_name, *argv);
				return -1;
			}
			ok++;
		} else if (strcmp(*argv, "rate") == 0) {
			NEXT_ARG();
			if (rate) {
				fprintf(stderr, "grx_tbf: duplicate \"rate\" specification\n");
				return -1;
			}
			if (get_rate(&rate, *argv)) {
				explain1("rate", *argv);
				return -1;
			}
			ok++;
		} else if (matches(*argv, "peakrate") == 0) {
			NEXT_ARG();
			if (prate) {
				fprintf(stderr, "grx_tbf: duplicate \"peakrate\" specification\n");
				return -1;
			}
			if (get_rate(&prate, *argv)) {
				explain1("peakrate", *argv);
				return -1;
			}
			ok++;
		} else if (matches(*argv, "overhead") == 0) {
			NEXT_ARG();
			if (overhead) {
				fprintf(stderr, "grx_tbf: duplicate \"overhead\" specification\n");
				return -1;
			}
			if (get_s8(&overhead, *argv, 10)) {
				explain1("overhead", *argv);
				return -1;
			}
			if (overhead < -ETH_ZLEN) {
				fprintf(stderr, "grx_tbf: negative overhead minimum: "
					"%i (minimal ethernet frame size)\n", -ETH_ZLEN);
				explain1("overhead", *argv);
				return -1;
			}
		} else if (strcmp(*argv, "help") == 0) {
			explain();
			return -1;
		} else {
			fprintf(stderr, "grx_tbf: unknown parameter \"%s\"\n", *argv);
			explain();
			return -1;
		}
		argc--; argv++;
	}

	int verdict = 0;

	/* Be nice to the user: try to emit all error messages in
	 * one go rather than reveal one more problem when a
	 * previous one has been fixed.
	 */
	if (!rate) {
		fprintf(stderr, "grx_tbf: the \"rate\" parameter is mandatory.\n");
		verdict = -1;
	}
	if (!burst) {
		fprintf(stderr, "grx_tbf: the \"burst\" parameter is mandatory.\n");
		verdict = -1;
	}
	if (prate) {
		if (!peakburst) {
			fprintf(stderr, "grx_tbf: when \"peakrate\" is specified, \"peakburst\" must also be specified.\n");
			verdict = -1;
		}
	}
	if (limit == 0) {
		fprintf(stderr, "grx_tbf: the \"limit\" parameter is mandatory.\n");
		verdict = -1;
	}

	if (verdict != 0) {
		explain();
		return verdict;
	}

	opt.rate = rate;
	opt.burst = burst;
	opt.overhead = overhead;
	opt.limit = limit;

	if (prate) {
		opt.peakrate = prate;
		opt.peakburst = peakburst;
	} else {
		opt.peakrate = opt.rate;
		opt.peakburst = opt.burst;
	}

	addattr_l(n, 1024, TCA_OPTIONS, &opt, sizeof(opt));
	return 0;
}

static int grx_tbf_print_opt(struct qdisc_util *qu, FILE *f, struct rtattr *opt)
{
	struct tc_grx_tbf_qopt *qopt;

	SPRINT_BUF(b1);

	if (opt == NULL)
		return 0;

	if (RTA_PAYLOAD(opt) < sizeof(struct tc_grx_tbf_qopt))
		return -1;

	qopt = RTA_DATA(opt);

	fprintf(f, "rate %s ", sprint_rate(qopt->rate, b1));
	fprintf(f, "peakrate %s ", sprint_rate(qopt->peakrate, b1));
	fprintf(f, "burst %s ", sprint_size(qopt->burst, b1));
	fprintf(f, "peakburst %s ", sprint_size(qopt->peakburst, b1));
	fprintf(f, "limit %u ", qopt->limit);
	fprintf(f, "overhead %hhi ", qopt->overhead);

	return 0;
}

struct qdisc_util grx_tbf_qdisc_util = {
	.id		= "grx_tbf",
	.parse_qopt	= grx_tbf_parse_opt,
	.print_qopt	= grx_tbf_print_opt,
};
