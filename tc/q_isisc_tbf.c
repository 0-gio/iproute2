/*
 * q_isisc_tbf.c		isisc_TBF
 *
 *		This program is free software; you can redistribute it and/or
 *		modify it under the terms of the GNU General Public License
 *		as published by the Free Software Foundation; either version
 *		2 of the License, or (at your option) any later version.
 */

#include <stdio.h>
#include <stdlib.h>
#include "utils.h"
#include "tc_util.h"
#include <linux/offload/sch_isisc_tbf.h>

static void explain(void)
{
	fprintf(stderr, "Usage: ... isisc_tbf rate BYTES/S burst BYTES\n"
			"           [ peakrate BYTES/S] [ peakburst BYTES ]\n");
}

static void explain1(const char *arg, const char *val)
{
	fprintf(stderr, "isisc_tbf: illegal value for \"%s\": \"%s\"\n", arg,
		val);
}

static int isisc_tbf_parse_opt(struct qdisc_util *qu, int argc, char **argv,
				  struct nlmsghdr *n, const char *dev)
{
	int ok = 0;
	struct tc_isisc_tbf_qopt opt = {};
	unsigned burst = 0, peakburst = 0;
	unsigned short overhead = 0;
	__u64 rate64 = 0, prate64 = 0;

	while (argc > 0) {
		if (matches(*argv, "burst") == 0) {
			const char *parm_name = *argv;

			NEXT_ARG();
			if (burst) {
				fprintf(stderr,
					"isisc_tbf: duplicate \"buffer/burst/maxburst\" specification\n");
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
				fprintf(stderr,
					"isisc_tbf: duplicate \"peakburst\" specification\n");
				return -1;
			}
			if (get_size(&peakburst, *argv) < 0) {
				explain1(parm_name, *argv);
				return -1;
			}
			ok++;
		} else if (strcmp(*argv, "rate") == 0) {
			NEXT_ARG();
			if (rate64) {
				fprintf(stderr,
					"isisc_tbf: duplicate \"rate\" specification\n");
				return -1;
			}
			if (get_rate64(&rate64, *argv)) {
				explain1("rate", *argv);
				return -1;
			}
			ok++;
		} else if (matches(*argv, "peakrate") == 0) {
			NEXT_ARG();
			if (prate64) {
				fprintf(stderr,
					"isisc_tbf: duplicate \"peakrate\" specification\n");
				return -1;
			}
			if (get_rate64(&prate64, *argv)) {
				explain1("peakrate", *argv);
				return -1;
			}
			ok++;
		} else if (strcmp(*argv, "help") == 0) {
			explain();
			return -1;
		} else {
			fprintf(stderr,
				"isisc_tbf: unknown parameter \"%s\"\n",
				*argv);
			explain();
			return -1;
		}
		argc--;
		argv++;
	}

	int verdict = 0;

	/* Be nice to the user: try to emit all error messages in
	 * one go rather than reveal one more problem when a
	 * previous one has been fixed.
	 */
	if (!rate64) {
		fprintf(stderr,
			"isisc_tbf: the \"rate\" parameter is mandatory.\n");
		verdict = -1;
	}
	if (!burst) {
		fprintf(stderr,
			"isisc_tbf: the \"burst\" parameter is mandatory.\n");
		verdict = -1;
	}
	if (prate64) {
		if (!peakburst) {
			fprintf(stderr,
				"isisc_tbf: when \"peakrate\" is specified, \"peakburst\" must also be specified.\n");
			verdict = -1;
		}
	}

	if (verdict != 0) {
		explain();
		return verdict;
	}

	opt.rate = (rate64 >= (1ULL << 32)) ? ~0U : rate64;
	opt.burst = burst;
	opt.overhead = overhead;

	if (prate64) {
		opt.peakrate = (prate64 >= (1ULL << 32)) ? ~0U : prate64;
		opt.peakburst = peakburst;
	} else {
		opt.peakrate = opt.rate;
		opt.peakburst = opt.burst;
	}

	addattr_l(n, 1024, TCA_OPTIONS, &opt, sizeof(opt));
	return 0;
}

static int isisc_tbf_print_opt(struct qdisc_util *qu, FILE *f,
				  struct rtattr *opt)
{
	struct tc_isisc_tbf_qopt *qopt;

	if (opt == NULL)
		return 0;

	if (RTA_PAYLOAD(opt) < sizeof(struct tc_isisc_tbf_qopt))
		return -1;

	qopt = RTA_DATA(opt);

	fprintf(f, "rate %u ", qopt->rate);
	fprintf(f, "peakrate %u ", qopt->peakrate);
	fprintf(f, "burst %u ", qopt->burst);
	fprintf(f, "peakburst %u ", qopt->peakburst);

	return 0;
}

struct qdisc_util isisc_tbf_qdisc_util = {
	.id = "isisc_tbf",
	.parse_qopt = isisc_tbf_parse_opt,
	.print_qopt = isisc_tbf_print_opt,
};
