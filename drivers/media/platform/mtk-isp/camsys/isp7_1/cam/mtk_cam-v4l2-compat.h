/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __MTK_CAM_V4L2_COMPAT_H
#define __MTK_CAM_V4L2_COMPAT_H

struct file;
struct v4l2_device;
struct mtk_cam_device;

/*
 * Vendor ioctl entry for the camsys video nodes.  Keeps the 5.10 vendor ABI
 * of the camera HAL (media request fd / raw feature in reserved[]).
 */
long mtk_cam_v4l2_ioctl(struct file *file, unsigned int cmd,
			unsigned long arg);

/*
 * Replace the fops of the subdev nodes created by
 * v4l2_device_register_subdev_nodes() so that the vendor reserved[] ABI of
 * the subdev ioctls survives the 7.3 core.
 */
void mtk_cam_v4l2_wrap_subdevs(struct v4l2_device *v4l2_dev);

/*
 * Replace the media device node fops so that MEDIA_IOC_SETUP_LINK can pass
 * the media request fd to the link notify callback.
 */
void mtk_cam_v4l2_wrap_media(struct mtk_cam_device *cam);

#endif /* __MTK_CAM_V4L2_COMPAT_H */
