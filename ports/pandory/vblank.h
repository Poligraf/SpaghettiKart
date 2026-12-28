#pragma once
/* The display's refresh (DRM_IOCTL_WAIT_VBLANK needs no DRM master, so it works beside SDL). See vblank.c. */
#ifdef __cplusplus
extern "C" {
#endif
int vb_open(double* period_ms);           /* measures 12 refreshes; 0 = cannot be used */
unsigned vb_count(void);                  /* the refresh count now; 0xFFFFFFFF = failed */
unsigned vb_wait_until(unsigned seq);     /* waits for that count, returns the count it woke at */
void vb_close(void);
#ifdef __cplusplus
}
#endif
