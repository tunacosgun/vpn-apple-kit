/* SPDX-License-Identifier: MIT */
/*
 * Copyright (c) 2026 Tunahan Coşgun <info@tunahancosgun.dev> & Duygu Durmuş <duygudurmus12@gmail.com> - Tunasoft Yazılım
 */

#include <sys/types.h>
#define MOBILE_WGQUICK_SUBSET

enum highlight_type {
	HighlightSection,
	HighlightField,
	HighlightPrivateKey,
	HighlightPublicKey,
	HighlightPresharedKey,
	HighlightIP,
	HighlightCidr,
	HighlightHost,
	HighlightPort,
	HighlightMTU,
	HighlightKeepalive,
	HighlightComment,
	HighlightDelimiter,
#ifndef MOBILE_WGQUICK_SUBSET
	HighlightTable,
	HighlightFwMark,
	HighlightSaveConfig,
	HighlightCmd,
#endif
	HighlightError,
	HighlightEnd
};

struct highlight_span {
	enum highlight_type type;
	size_t start, len;
};

struct highlight_span *highlight_config(const char *config);
