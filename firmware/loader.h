#ifndef LOADER_H
#define LOADER_H
/* Listen on the console UART for `window_ms`. If the host sends 'U', receive
 * an image (see common/image.h), CRC-check it and program it into "flash".
 * Replies: 'A' (ready), then 'K' (ok) or 'E'<code> (error).
 * Returns 1 if an image was written, 0 if nothing happened, -1 on error. */
int loader_poll(int window_ms);

/* Read + validate the image in "flash". Returns payload length (copied into
 * out, which must hold IMG_MAX_PAYLOAD bytes) or a negative error. */
int loader_load_image(unsigned char *out);
#endif
