// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2022, Sylvain Huet, Ambermind
// Optional software MPEG-1 video primitives (PL_MPEG, MIT license).
#include "minimacy.h"

#ifdef WITH_VIDEO
#define PL_MPEG_IMPLEMENTATION
#include "pl_mpeg.h"

typedef struct {
	LB header;
	FORGET forget;
	MARK mark;
	plm_t *decoder;
} Video;

static int videoForget(LB *lb)
{
	Video *video = (Video *)lb;
	if (video->decoder) {
		plm_destroy(video->decoder);
		video->decoder = NULL;
	}
	return 0;
}

static int fun_videoOpen(Thread *th)
{
	LB *path = STACK_PNT(th, 0);
	Video *video;
	plm_t *decoder;
	if (!path) FUN_RETURN_NIL;
	decoder = plm_create_with_filename((const char *)STR_START(path));
	if (!decoder || !plm_get_video_enabled(decoder)) {
		if (decoder) plm_destroy(decoder);
		FUN_RETURN_NIL;
	}
	plm_set_audio_enabled(decoder, FALSE);
	video = (Video *)memoryAllocNative(sizeof(Video), DBG_BIN, videoForget, NULL);
	if (!video) { plm_destroy(decoder); return EXEC_OM; }
	video->decoder = decoder;
	FUN_RETURN_PNT((LB *)video);
}

static int fun_videoNextFrame(Thread *th)
{
	Video *video = (Video *)STACK_PNT(th, 0);
	plm_frame_t *frame;
	LBitmap *bitmap;
	int x, y;
	if (!video || !video->decoder) FUN_RETURN_NIL;
	frame = plm_decode_video(video->decoder);
	if (!frame || frame->width <= 0 || frame->height <= 0 ||
		frame->width > BITMAP_MAX_LENGTH || frame->height > BITMAP_MAX_LENGTH)
		FUN_RETURN_NIL;
	/* Return native-size RGB bitmaps; pre-process assets to the target size. */
	bitmap = _bitmapCreate(frame->width, frame->height);
	if (!bitmap) return EXEC_OM;
	for (y = 0; y < frame->height; y++) {
		for (x = 0; x < frame->width; x++) {
			int yy = frame->y.data[y * frame->y.width + x];
			int cb = frame->cb.data[(y / 2) * frame->cb.width + (x / 2)] - 128;
			int cr = frame->cr.data[(y / 2) * frame->cr.width + (x / 2)] - 128;
			int r = yy + ((359 * cr) >> 8);
			int g = yy - ((88 * cb + 183 * cr) >> 8);
			int b = yy + ((454 * cb) >> 8);
			if (r < 0) r = 0; else if (r > 255) r = 255;
			if (g < 0) g = 0; else if (g > 255) g = 255;
			if (b < 0) b = 0; else if (b > 255) b = 255;
			bitmap->start32[y * bitmap->next32 + x] = (int)(0xff000000u | (r << 16) | (g << 8) | b);
		}
	}
	FUN_RETURN_PNT((LB *)bitmap);
}

static int fun_videoClose(Thread *th)
{
	Video *video = (Video *)STACK_PNT(th, 0);
	if (video && video->decoder) {
		plm_destroy(video->decoder);
		video->decoder = NULL;
	}
	FUN_RETURN_NIL;
}
#endif

int systemVideoInit(Pkg *system)
{
#ifdef WITH_VIDEO
	static const Native nativeDefs[] = {
		{ NATIVE_FUN, "videoOpen", fun_videoOpen, "fun Str -> Video" },
		{ NATIVE_FUN, "videoNextFrame", fun_videoNextFrame, "fun Video -> Bitmap" },
		{ NATIVE_FUN, "videoClose", fun_videoClose, "fun Video -> a1" },
	};
	pkgAddType(system, "Video");
	NATIVE_DEF(nativeDefs);
#endif
	return 0;
}
