// SPDX-License-Identifier: GPL-2.0
/*
 * Vendor-owned V4L2 ioctl entry points for the MTK camera HAL.
 *
 * The camera HAL was built against the 5.10 UAPI and passes per-request data
 * through reserved[] fields of several V4L2 structures:
 *
 *   v4l2_selection.reserved[0]              media request fd
 *   v4l2_format.pix_mp.reserved[0..3]       media request fd
 *   v4l2_format.pix_mp.reserved[4..6]       raw feature flags
 *   v4l2_subdev_format.reserved[0]          media request fd
 *   v4l2_subdev_format.reserved[1..2]       mtk_cam_resource user pointer
 *   v4l2_subdev_selection.reserved[1..2]    mtk_cam_resource user pointer
 *   v4l2_subdev_frame_interval.reserved[0]  V4L2_SUBDEV_FORMAT_TRY marker
 *   media_link_desc.reserved[0]             media request fd
 *
 * The 7.3 core clears those fields before the driver callbacks, and for the
 * subdev structures it inserted @stream/@which in front of reserved[], so the
 * vendor fields land in the wrong slots.  The 7.3 GKI tree does not carry the
 * 5.10 v4l2 vendor hook layer at all, so instead of patching the core this
 * driver takes over the ioctl entry points it owns: the camsys video nodes,
 * the subdev nodes created for its subdevices, and its media device node.
 * The 5.10 layout is translated here, before the driver sees the request.
 */

#include <linux/fs.h>
#include <linux/kernel.h>
#include <linux/mutex.h>
#include <linux/string.h>
#include <linux/uaccess.h>

#include <media/media-device.h>
#include <media/media-devnode.h>
#include <media/media-entity.h>
#include <media/v4l2-dev.h>
#include <media/v4l2-device.h>
#include <media/v4l2-fh.h>
#include <media/v4l2-ioctl.h>
#include <media/v4l2-mc.h>
#include <media/v4l2-subdev.h>

#include "mtk_camera-videodev2.h"
#include "mtk_cam.h"
#include "mtk_cam-v4l2-compat.h"

/* ---------------------------------------------------------------------------
 * Pixel format descriptions
 *
 * The 5.10 GKI v4l2 core called android_vh_fill_ext_fmtdesc() for formats it
 * did not know; 7.3 no longer has that hook and would warn on every MTK
 * format.  Fill the description in the vendor ioctl entry instead.
 */
static const struct {
	u32 fourcc;
	const char *descr;
} mtk_cam_fmtdesc_descrs[] = {
	{ V4L2_PIX_FMT_YUYV10, "YUYV 4:2:2 10 bits" },
	{ V4L2_PIX_FMT_YVYU10, "YVYU 4:2:2 10 bits" },
	{ V4L2_PIX_FMT_UYVY10, "UYVY 4:2:2 10 bits" },
	{ V4L2_PIX_FMT_VYUY10, "VYUY 4:2:2 10 bits" },
	{ V4L2_PIX_FMT_NV12_10, "Y/CbCr 4:2:0 10 bits" },
	{ V4L2_PIX_FMT_NV21_10, "Y/CrCb 4:2:0 10 bits" },
	{ V4L2_PIX_FMT_NV16_10, "Y/CbCr 4:2:2 10 bits" },
	{ V4L2_PIX_FMT_NV61_10, "Y/CrCb 4:2:2 10 bits" },
	{ V4L2_PIX_FMT_NV12_12, "Y/CbCr 4:2:0 12 bits" },
	{ V4L2_PIX_FMT_NV21_12, "Y/CrCb 4:2:0 12 bits" },
	{ V4L2_PIX_FMT_NV16_12, "Y/CbCr 4:2:2 12 bits" },
	{ V4L2_PIX_FMT_NV61_12, "Y/CrCb 4:2:2 12 bits" },
	{ V4L2_PIX_FMT_MTISP_SBGGR10, "10-bit Bayer BGGR MTISP Packed" },
	{ V4L2_PIX_FMT_MTISP_SGBRG10, "10-bit Bayer GBRG MTISP Packed" },
	{ V4L2_PIX_FMT_MTISP_SGRBG10, "10-bit Bayer GRBG MTISP Packed" },
	{ V4L2_PIX_FMT_MTISP_SRGGB10, "10-bit Bayer RGGB MTISP Packed" },
	{ V4L2_PIX_FMT_MTISP_SBGGR12, "12-bit Bayer BGGR MTISP Packed" },
	{ V4L2_PIX_FMT_MTISP_SGBRG12, "12-bit Bayer GBRG MTISP Packed" },
	{ V4L2_PIX_FMT_MTISP_SGRBG12, "12-bit Bayer GRBG MTISP Packed" },
	{ V4L2_PIX_FMT_MTISP_SRGGB12, "12-bit Bayer RGGB MTISP Packed" },
	{ V4L2_PIX_FMT_MTISP_SBGGR14, "14-bit Bayer BGGR MTISP Packed" },
	{ V4L2_PIX_FMT_MTISP_SGBRG14, "14-bit Bayer GBRG MTISP Packed" },
	{ V4L2_PIX_FMT_MTISP_SGRBG14, "14-bit Bayer GRBG MTISP Packed" },
	{ V4L2_PIX_FMT_MTISP_SRGGB14, "14-bit Bayer RGGB MTISP Packed" },
	{ V4L2_PIX_FMT_MTISP_SBGGR8F, "8-bit Enhanced BGGR Packed" },
	{ V4L2_PIX_FMT_MTISP_SGBRG8F, "8-bit Enhanced GBRG Packed" },
	{ V4L2_PIX_FMT_MTISP_SGRBG8F, "8-bit Enhanced GRBG Packed" },
	{ V4L2_PIX_FMT_MTISP_SRGGB8F, "8-bit Enhanced RGGB Packed" },
	{ V4L2_PIX_FMT_MTISP_SBGGR10F, "10-bit Enhanced BGGR Packed" },
	{ V4L2_PIX_FMT_MTISP_SGBRG10F, "10-bit Enhanced GBRG Packed" },
	{ V4L2_PIX_FMT_MTISP_SGRBG10F, "10-bit Enhanced GRBG Packed" },
	{ V4L2_PIX_FMT_MTISP_SRGGB10F, "10-bit Enhanced RGGB Packed" },
	{ V4L2_PIX_FMT_MTISP_SBGGR12F, "12-bit Enhanced BGGR Packed" },
	{ V4L2_PIX_FMT_MTISP_SGBRG12F, "12-bit Enhanced GBRG Packed" },
	{ V4L2_PIX_FMT_MTISP_SGRBG12F, "12-bit Enhanced GRBG Packed" },
	{ V4L2_PIX_FMT_MTISP_SRGGB12F, "12-bit Enhanced RGGB Packed" },
	{ V4L2_PIX_FMT_MTISP_SBGGR14F, "14-bit Enhanced BGGR Packed" },
	{ V4L2_PIX_FMT_MTISP_SGBRG14F, "14-bit Enhanced GBRG Packed" },
	{ V4L2_PIX_FMT_MTISP_SGRBG14F, "14-bit Enhanced GRBG Packed" },
	{ V4L2_PIX_FMT_MTISP_SRGGB14F, "14-bit Enhanced RGGB Packed" },
	{ V4L2_PIX_FMT_MTISP_NV12_10P, "Y/CbCr 4:2:0 10 bits packed" },
	{ V4L2_PIX_FMT_MTISP_NV21_10P, "Y/CrCb 4:2:0 10 bits packed" },
	{ V4L2_PIX_FMT_MTISP_NV16_10P, "Y/CbCr 4:2:2 10 bits packed" },
	{ V4L2_PIX_FMT_MTISP_NV61_10P, "Y/CrCb 4:2:2 10 bits packed" },
	{ V4L2_PIX_FMT_MTISP_YUYV10P, "YUYV 4:2:2 10 bits packed" },
	{ V4L2_PIX_FMT_MTISP_YVYU10P, "YVYU 4:2:2 10 bits packed" },
	{ V4L2_PIX_FMT_MTISP_UYVY10P, "UYVY 4:2:2 10 bits packed" },
	{ V4L2_PIX_FMT_MTISP_VYUY10P, "VYUY 4:2:2 10 bits packed" },
	{ V4L2_PIX_FMT_MTISP_NV12_12P, "Y/CbCr 4:2:0 12 bits packed" },
	{ V4L2_PIX_FMT_MTISP_NV21_12P, "Y/CrCb 4:2:0 12 bits packed" },
	{ V4L2_PIX_FMT_MTISP_NV16_12P, "Y/CbCr 4:2:2 12 bits packed" },
	{ V4L2_PIX_FMT_MTISP_NV61_12P, "Y/CrCb 4:2:2 12 bits packed" },
	{ V4L2_PIX_FMT_MTISP_YUYV12P, "YUYV 4:2:2 12 bits packed" },
	{ V4L2_PIX_FMT_MTISP_YVYU12P, "YVYU 4:2:2 12 bits packed" },
	{ V4L2_PIX_FMT_MTISP_UYVY12P, "UYVY 4:2:2 12 bits packed" },
	{ V4L2_PIX_FMT_MTISP_VYUY12P, "VYUY 4:2:2 12 bits packed" },
	{ V4L2_PIX_FMT_MTISP_NV12_UFBC, "YCbCr 420 8 bits compress" },
	{ V4L2_PIX_FMT_MTISP_NV21_UFBC, "YCrCb 420 8 bits compress" },
	{ V4L2_PIX_FMT_MTISP_NV12_10_UFBC, "YCbCr 420 10 bits compress" },
	{ V4L2_PIX_FMT_MTISP_NV21_10_UFBC, "YCrCb 420 10 bits compress" },
	{ V4L2_PIX_FMT_MTISP_NV12_12_UFBC, "YCbCr 420 12 bits compress" },
	{ V4L2_PIX_FMT_MTISP_NV21_12_UFBC, "YCrCb 420 12 bits compress" },
	{ V4L2_PIX_FMT_MTISP_BAYER8_UFBC, "RAW 8 bits compress" },
	{ V4L2_PIX_FMT_MTISP_BAYER10_UFBC, "RAW 10 bits compress" },
	{ V4L2_PIX_FMT_MTISP_BAYER12_UFBC, "RAW 12 bits compress" },
	{ V4L2_PIX_FMT_MTISP_BAYER14_UFBC, "RAW 14 bits compress" },
	{ V4L2_META_FMT_MTISP_3A, "AE/AWB Histogram" },
	{ V4L2_META_FMT_MTISP_AF, "AF Histogram" },
	{ V4L2_META_FMT_MTISP_LCS, "Local Contrast Enhancement Stat" },
	{ V4L2_META_FMT_MTISP_LMV, "Local Motion Vector Histogram" },
	{ V4L2_META_FMT_MTISP_PARAMS, "MTK ISP Tuning Metadata" },
	{ V4L2_PIX_FMT_MTISP_SGRB8F, "8-bit 3 plane GRB Packed" },
	{ V4L2_PIX_FMT_MTISP_SGRB10F, "10-bit 3 plane GRB Packed" },
	{ V4L2_PIX_FMT_MTISP_SGRB12F, "12-bit 3 plane GRB Packed" },
};

static void mtk_cam_compat_fill_fmtdesc(struct v4l2_fmtdesc *f)
{
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(mtk_cam_fmtdesc_descrs); i++) {
		if (mtk_cam_fmtdesc_descrs[i].fourcc == f->pixelformat) {
			strscpy((char *)f->description,
				mtk_cam_fmtdesc_descrs[i].descr,
				sizeof(f->description));
			return;
		}
	}

	/* Unknown format: print the fourcc, like the core used to. */
	snprintf((char *)f->description, sizeof(f->description), "%p4cc",
		 &f->pixelformat);
}

static int mtk_cam_compat_enum_fmt(struct file *file, unsigned long arg)
{
	struct video_device *vdev = video_devdata(file);
	const struct v4l2_ioctl_ops *ops = vdev->ioctl_ops;
	struct v4l2_fmtdesc f;
	int (*fn)(struct file *, void *, struct v4l2_fmtdesc *);
	int ret;

	if (!ops)
		return -ENOTTY;

	memset(&f, 0, sizeof(f));
	if (copy_from_user(&f, (void __user *)arg,
			   offsetof(struct v4l2_fmtdesc, type) +
			   sizeof(f.type)))
		return -EFAULT;

	switch (f.type) {
	case V4L2_BUF_TYPE_VIDEO_CAPTURE:
	case V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE:
		fn = ops->vidioc_enum_fmt_vid_cap;
		break;
	case V4L2_BUF_TYPE_VIDEO_OUTPUT:
	case V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE:
		fn = ops->vidioc_enum_fmt_vid_out;
		break;
	case V4L2_BUF_TYPE_META_CAPTURE:
		fn = ops->vidioc_enum_fmt_meta_cap;
		break;
	case V4L2_BUF_TYPE_META_OUTPUT:
		fn = ops->vidioc_enum_fmt_meta_out;
		break;
	default:
		return -ENOIOCTLCMD;
	}

	if (!fn)
		return -EINVAL;

	ret = fn(file, NULL, &f);
	if (ret)
		return ret;

	mtk_cam_compat_fill_fmtdesc(&f);

	if (copy_to_user((void __user *)arg, &f, sizeof(f)))
		return -EFAULT;

	return 0;
}

/*
 * VIDIOC_S_SELECTION: the core copies the structure only up to the rect and
 * zeroes the tail, so the request fd the HAL stores in reserved[0] never
 * reaches mtk_cam_vidioc_s_selection().  Copy the full structure here.
 */
static int mtk_cam_compat_s_selection(struct file *file, unsigned long arg)
{
	struct video_device *vdev = video_devdata(file);
	const struct v4l2_ioctl_ops *ops = vdev->ioctl_ops;
	struct v4l2_selection sel;
	u32 type;
	int ret;

	if (!ops || !ops->vidioc_s_selection)
		return -ENOTTY;

	if (copy_from_user(&sel, (void __user *)arg, sizeof(sel)))
		return -EFAULT;

	type = sel.type;
	if (type == V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE)
		sel.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	else if (type == V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE)
		sel.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;

	/* NB: the INFO_FL_PRIO check of the core is skipped; the camera HAL
	 * is the only user of these nodes.
	 */
	ret = ops->vidioc_s_selection(file, NULL, &sel);
	sel.type = type;

	if (!ret && copy_to_user((void __user *)arg, &sel, sizeof(sel)))
		ret = -EFAULT;

	return ret;
}

/*
 * VIDIOC_S_FMT / VIDIOC_TRY_FMT on the mplane video nodes: the core clears
 * the tail of v4l2_pix_format_mplane before calling the driver, which drops
 * the media request fd (reserved[0..3]) and the raw feature flags
 * (reserved[4..6]) the HAL passes.  Reproduce the core's mplane path here,
 * minus that clearing.
 */
static int mtk_cam_compat_fmt(struct file *file, unsigned int cmd,
			      unsigned long arg)
{
	struct video_device *vdev = video_devdata(file);
	const struct v4l2_ioctl_ops *ops = vdev->ioctl_ops;
	struct v4l2_format f;
	int (*fn)(struct file *, void *, struct v4l2_format *);
	unsigned int i;
	int ret;

	if (!ops)
		return -ENOTTY;

	if (copy_from_user(&f, (void __user *)arg, sizeof(f)))
		return -EFAULT;

	switch (f.type) {
	case V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE:
		fn = cmd == VIDIOC_S_FMT ? ops->vidioc_s_fmt_vid_cap_mplane :
					   ops->vidioc_try_fmt_vid_cap_mplane;
		break;
	case V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE:
		fn = cmd == VIDIOC_S_FMT ? ops->vidioc_s_fmt_vid_out_mplane :
					   ops->vidioc_try_fmt_vid_out_mplane;
		break;
	default:
		/* Other buffer types do not carry vendor data: let the core
		 * handle them as usual.
		 */
		return -ENOIOCTLCMD;
	}

	if (!fn)
		return -ENOTTY;

	f.fmt.pix_mp.num_planes = min_t(u32, f.fmt.pix_mp.num_planes,
					VIDEO_MAX_PLANES);

	if (cmd == VIDIOC_S_FMT) {
		ret = v4l_enable_media_source(vdev);
		if (ret)
			return ret;
	}

	/*
	 * Keep pix_mp.reserved[] intact (vendor ABI); still zero the unused
	 * per-plane padding, exactly like the core does.
	 */
	for (i = 0; i < f.fmt.pix_mp.num_planes; i++)
		memset(f.fmt.pix_mp.plane_fmt[i].reserved, 0,
		       sizeof(f.fmt.pix_mp.plane_fmt[i].reserved));

	ret = fn(file, NULL, &f);
	if (!ret && copy_to_user((void __user *)arg, &f, sizeof(f)))
		ret = -EFAULT;

	return ret;
}

long mtk_cam_v4l2_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	switch (cmd) {
	case VIDIOC_ENUM_FMT:
		return mtk_cam_compat_enum_fmt(file, arg);
	case VIDIOC_S_SELECTION:
		return mtk_cam_compat_s_selection(file, arg);
	case VIDIOC_S_FMT:
	case VIDIOC_TRY_FMT: {
		int ret = mtk_cam_compat_fmt(file, cmd, arg);

		if (ret != -ENOIOCTLCMD)
			return ret;
		break;
	}
	default:
		break;
	}

	return video_ioctl2(file, cmd, arg);
}

/* ---------------------------------------------------------------------------
 * Subdev nodes
 *
 * v4l2_device_register_subdev_nodes() creates the v4l-subdev nodes with the
 * core fops.  Swap in the vendor copy so that the 5.10 reserved[] ABI of the
 * subdev format/selection/interval ioctls survives the 7.3 core (which both
 * shifts the fields and zeroes reserved[]).
 */
static const struct v4l2_file_operations *mtk_cam_subdev_orig_fops;
static struct v4l2_file_operations mtk_cam_subdev_fops;

#if IS_ENABLED(CONFIG_VIDEO_V4L2_SUBDEV_API)
static u64 mtk_cam_compat_client_caps(struct v4l2_subdev_fh *subdev_fh)
{
	return subdev_fh->client_caps;
}
#else
static u64 mtk_cam_compat_client_caps(struct v4l2_subdev_fh *subdev_fh)
{
	return 0;
}
#endif

static struct v4l2_subdev_state *
mtk_cam_compat_subdev_state(struct v4l2_subdev *sd,
			    struct v4l2_subdev_fh *subdev_fh, u32 which)
{
	if (which == V4L2_SUBDEV_FORMAT_TRY) {
#if IS_ENABLED(CONFIG_VIDEO_V4L2_SUBDEV_API)
		return subdev_fh->state;
#else
		return NULL;
#endif
	}

	return v4l2_subdev_get_unlocked_active_state(sd);
}

static int mtk_cam_compat_subdev_s_fmt(struct file *file, unsigned long arg)
{
	struct video_device *vdev = video_devdata(file);
	struct v4l2_subdev *sd = vdev_to_v4l2_subdev(vdev);
	struct v4l2_subdev_fh *subdev_fh = to_v4l2_subdev_fh(file_to_v4l2_fh(file));
	struct v4l2_subdev_state *state;
	struct v4l2_subdev_format f;
	bool streams;
	int i, ret;

	if (copy_from_user(&f, (void __user *)arg, sizeof(f)))
		return -EFAULT;

	if (f.which != V4L2_SUBDEV_FORMAT_TRY &&
	    test_bit(V4L2_FL_SUBDEV_RO_DEVNODE, &vdev->flags))
		return -EPERM;

	streams = mtk_cam_compat_client_caps(subdev_fh) &
		  V4L2_SUBDEV_CLIENT_CAP_STREAMS;

	if (!streams) {
		u32 last = f.stream;	/* reserved[0] of the 5.10 ABI */

		f.stream = 0;
		for (i = ARRAY_SIZE(f.reserved) - 1; i > 0; i--)
			f.reserved[i] = f.reserved[i - 1];
		f.reserved[0] = last;
	}

	state = mtk_cam_compat_subdev_state(sd, subdev_fh, f.which);

	if (state)
		v4l2_subdev_lock_state(state);
	ret = v4l2_subdev_call(sd, pad, set_fmt, state, &f);
	if (state)
		v4l2_subdev_unlock_state(state);

	if (!ret && copy_to_user((void __user *)arg, &f, sizeof(f)))
		ret = -EFAULT;

	return ret;
}

static int mtk_cam_compat_subdev_s_selection(struct file *file,
					     unsigned long arg)
{
	struct video_device *vdev = video_devdata(file);
	struct v4l2_subdev *sd = vdev_to_v4l2_subdev(vdev);
	struct v4l2_subdev_fh *subdev_fh = to_v4l2_subdev_fh(file_to_v4l2_fh(file));
	struct v4l2_subdev_state *state;
	struct v4l2_subdev_selection sel;
	bool streams;
	int i, ret;

	if (copy_from_user(&sel, (void __user *)arg, sizeof(sel)))
		return -EFAULT;

	if (sel.which != V4L2_SUBDEV_FORMAT_TRY &&
	    test_bit(V4L2_FL_SUBDEV_RO_DEVNODE, &vdev->flags))
		return -EPERM;

	streams = mtk_cam_compat_client_caps(subdev_fh) &
		  V4L2_SUBDEV_CLIENT_CAP_STREAMS;

	if (!streams) {
		u32 last = sel.stream;	/* reserved[0] of the 5.10 ABI */

		sel.stream = 0;
		for (i = ARRAY_SIZE(sel.reserved) - 1; i > 0; i--)
			sel.reserved[i] = sel.reserved[i - 1];
		sel.reserved[0] = last;
	}

	state = mtk_cam_compat_subdev_state(sd, subdev_fh, sel.which);

	if (state)
		v4l2_subdev_lock_state(state);
	ret = v4l2_subdev_call(sd, pad, set_selection, state, &sel);
	if (state)
		v4l2_subdev_unlock_state(state);

	if (!ret && copy_to_user((void __user *)arg, &sel, sizeof(sel)))
		ret = -EFAULT;

	return ret;
}

static int mtk_cam_compat_subdev_s_interval(struct file *file,
					    unsigned long arg)
{
	struct video_device *vdev = video_devdata(file);
	struct v4l2_subdev *sd = vdev_to_v4l2_subdev(vdev);
	struct v4l2_subdev_fh *subdev_fh = to_v4l2_subdev_fh(file_to_v4l2_fh(file));
	struct v4l2_subdev_state *state;
	struct v4l2_subdev_frame_interval fi;
	bool streams;
	u32 which;
	int i, ret;

	if (copy_from_user(&fi, (void __user *)arg, sizeof(fi)))
		return -EFAULT;

	streams = mtk_cam_compat_client_caps(subdev_fh) &
		  V4L2_SUBDEV_CLIENT_CAP_STREAMS;

	if (!streams) {
		u32 first = fi.stream;	/* reserved[0] of the 5.10 ABI */
		u32 second = fi.which;	/* reserved[1] of the 5.10 ABI */

		/* The HAL stores the try marker in reserved[0] instead of
		 * setting @which; carry it over.
		 */
		which = fi.which;
		if (first == V4L2_SUBDEV_FORMAT_TRY)
			which = V4L2_SUBDEV_FORMAT_TRY;

		fi.stream = 0;
		for (i = ARRAY_SIZE(fi.reserved) - 1; i > 1; i--)
			fi.reserved[i] = fi.reserved[i - 2];
		fi.reserved[1] = second;
		fi.reserved[0] = first;
		fi.which = which;
	}

	if (fi.which != V4L2_SUBDEV_FORMAT_TRY &&
	    test_bit(V4L2_FL_SUBDEV_RO_DEVNODE, &vdev->flags))
		return -EPERM;

	state = mtk_cam_compat_subdev_state(sd, subdev_fh, fi.which);

	if (state)
		v4l2_subdev_lock_state(state);
	ret = v4l2_subdev_call(sd, pad, set_frame_interval, state, &fi);
	if (state)
		v4l2_subdev_unlock_state(state);

	if (!ret && copy_to_user((void __user *)arg, &fi, sizeof(fi)))
		ret = -EFAULT;

	return ret;
}

static long mtk_cam_subdev_ioctl(struct file *file, unsigned int cmd,
				 unsigned long arg)
{
	switch (cmd) {
	case VIDIOC_SUBDEV_S_FMT:
		return mtk_cam_compat_subdev_s_fmt(file, arg);
	case VIDIOC_SUBDEV_S_SELECTION:
		return mtk_cam_compat_subdev_s_selection(file, arg);
	case VIDIOC_SUBDEV_S_FRAME_INTERVAL:
		return mtk_cam_compat_subdev_s_interval(file, arg);
	default:
		return mtk_cam_subdev_orig_fops->unlocked_ioctl(file, cmd, arg);
	}
}

void mtk_cam_v4l2_wrap_subdevs(struct v4l2_device *v4l2_dev)
{
	struct v4l2_subdev *sd;
	unsigned long flags;

	if (!v4l2_dev)
		return;

	spin_lock_irqsave(&v4l2_dev->lock, flags);
	list_for_each_entry(sd, &v4l2_dev->subdevs, list) {
		struct video_device *vdev = sd->devnode;

		if (!vdev || vdev->fops == &mtk_cam_subdev_fops)
			continue;

		if (!mtk_cam_subdev_orig_fops) {
			mtk_cam_subdev_orig_fops = vdev->fops;
			mtk_cam_subdev_fops = *vdev->fops;
			mtk_cam_subdev_fops.unlocked_ioctl = mtk_cam_subdev_ioctl;
		}

		vdev->fops = &mtk_cam_subdev_fops;
	}
	spin_unlock_irqrestore(&v4l2_dev->lock, flags);
}

/* ---------------------------------------------------------------------------
 * Media device node
 *
 * MEDIA_IOC_SETUP_LINK carries the media request fd in media_link_desc.
 * reserved[0]; the core drops it while copying the descriptor.  Take over the
 * media devnode ioctl for that one command and keep the fd in the driver until
 * the link notify callback has run.
 */
static const struct media_file_operations *mtk_cam_media_orig_fops;
static struct media_file_operations mtk_cam_media_fops;

static struct media_entity *
mtk_cam_compat_find_entity(struct media_device *mdev, u32 id)
{
	struct media_entity *entity;
	u32 next = id & MEDIA_ENT_ID_FLAG_NEXT;

	id &= ~MEDIA_ENT_ID_FLAG_NEXT;

	media_device_for_each_entity(entity, mdev) {
		if (((media_entity_id(entity) == id) && !next) ||
		    ((media_entity_id(entity) > id) && next))
			return entity;
	}

	return NULL;
}

static long mtk_cam_media_ioctl(struct file *file, unsigned int cmd,
				unsigned long arg)
{
	struct media_devnode *devnode = media_devnode_data(file);
	struct media_device *mdev;
	struct mtk_cam_device *cam;
	struct media_link_desc linkd;
	struct media_entity *source, *sink;
	struct media_link *link;
	long ret;

	if (cmd != MEDIA_IOC_SETUP_LINK)
		return mtk_cam_media_orig_fops->ioctl(file, cmd, arg);

	mdev = devnode->media_dev;
	cam = container_of(mdev, struct mtk_cam_device, media_dev);

	if (copy_from_user(&linkd, (void __user *)arg, sizeof(linkd)))
		return -EFAULT;

	mutex_lock(&mdev->graph_mutex);

	source = mtk_cam_compat_find_entity(mdev, linkd.source.entity);
	sink = mtk_cam_compat_find_entity(mdev, linkd.sink.entity);
	if (!source || !sink ||
	    linkd.source.index >= source->num_pads ||
	    linkd.sink.index >= sink->num_pads) {
		ret = -EINVAL;
		goto out_unlock;
	}

	link = media_entity_find_link(&source->pads[linkd.source.index],
				      &sink->pads[linkd.sink.index]);
	if (!link) {
		ret = -EINVAL;
		goto out_unlock;
	}

	WRITE_ONCE(cam->link_request_fd, linkd.reserved[0]);
	ret = __media_entity_setup_link(link, linkd.flags);
	WRITE_ONCE(cam->link_request_fd, 0);

out_unlock:
	mutex_unlock(&mdev->graph_mutex);
	return ret;
}

void mtk_cam_v4l2_wrap_media(struct mtk_cam_device *cam)
{
	struct media_devnode *devnode;

	if (!cam)
		return;

	devnode = cam->media_dev.devnode;
	if (!devnode || devnode->fops == &mtk_cam_media_fops)
		return;

	mtk_cam_media_orig_fops = devnode->fops;
	mtk_cam_media_fops = *mtk_cam_media_orig_fops;
	mtk_cam_media_fops.ioctl = mtk_cam_media_ioctl;
	devnode->fops = &mtk_cam_media_fops;
}
