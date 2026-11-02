/*
 * This copyright notice applies to this header file only:
 *
 * Copyright (c) 2010-2024 NVIDIA Corporation
 *
 * Permission is hereby granted, free of charge, to any person
 * obtaining a copy of this software and associated documentation
 * files (the "Software"), to deal in the Software without
 * restriction, including without limitation the rights to use,
 * copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the software, and to permit persons to whom the
 * software is furnished to do so, subject to the following
 * conditions:
 *
 * The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES
 * OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 * NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
 * HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
 * WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
 * OTHER DEALINGS IN THE SOFTWARE.
 */

// Copyright (c) 2026 Hygon Information Technology Co., Ltd.
// SPDX-License-Identifier: BSD-3-Clause

/*****************************************************************************************************/
//! \file macviddec.h
//! MACDECODE API provides video decoding interface to MAC HCU devices.
//! This file contains constants, structure definitions and function prototypes
//! used for decoding.
/*****************************************************************************************************/

#if !defined(__MAC_VIDEO_H__)
#define __MAC_VIDEO_H__

#ifndef HIP_INCLUDE_HIP_HIP_RUNTIME_H
#include <hip/hip_runtime.h>
#endif // HIP_INCLUDE_HIP_HIP_RUNTIME_H

#if defined(_WIN64) || defined(__LP64__) || defined(__x86_64) || defined(AMD64) || defined(_M_AMD64)
#define __MACVID_DEVPTR64
#endif

#if defined(_WIN32) || defined(__CYGWIN__)
#define MACAPI __stdcall
#else
#define MACAPI
#endif

#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */

typedef void *MACvideodecoder;
typedef struct _MACcontextlock_st *MACvideoctxlock;

/*********************************************************************************/
//! \enum macVideoCodec
//! Video codec enums
//! These enums are used in MACVIDDECODECREATEINFO and MACVIDDECODECAPS structures
/*********************************************************************************/
typedef enum macVideoCodec_enum {
  macVideoCodec_MPEG1 = 0, /**<  MPEG1             */
  macVideoCodec_MPEG2, /**<  MPEG2             */
  macVideoCodec_MPEG4, /**<  MPEG4             */
  macVideoCodec_VC1, /**<  VC1               */
  macVideoCodec_H264, /**<  H264              */
  macVideoCodec_JPEG, /**<  JPEG              */
  macVideoCodec_H264_SVC, /**<  H264-SVC          */
  macVideoCodec_H264_MVC, /**<  H264-MVC          */
  macVideoCodec_HEVC, /**<  HEVC              */
  macVideoCodec_VP8, /**<  VP8               */
  macVideoCodec_VP9, /**<  VP9               */
  macVideoCodec_AV1, /**<  AV1               */
  macVideoCodec_NumCodecs, /**<  Max codecs        */
  // Uncompressed YUV
  macVideoCodec_YUV420 =
      (('I' << 24) | ('Y' << 16) | ('U' << 8) | ('V')), /**< Y,U,V (4:2:0) */
  macVideoCodec_YV12 =
      (('Y' << 24) | ('V' << 16) | ('1' << 8) | ('2')), /**< Y,V,U (4:2:0) */
  macVideoCodec_NV12 =
      (('N' << 24) | ('V' << 16) | ('1' << 8) | ('2')), /**< Y,UV  (4:2:0) */
  macVideoCodec_YUYV =
      (('Y' << 24) | ('U' << 16) | ('Y' << 8) |
       ('V')), /**< YUYV/YUY2 (4:2:2)  */
  macVideoCodec_UYVY =
      (('U' << 24) | ('Y' << 16) | ('V' << 8) | ('Y')) /**< UYVY (4:2:2) */
} macVideoCodec;

/*********************************************************************************/
//! \enum macVideoSurfaceFormat
//! Video surface format enums used for output format of decoded output
//! These enums are used in MACVIDDECODECREATEINFO structure
/*********************************************************************************/
typedef enum macVideoSurfaceFormat_enum {
  macVideoSurfaceFormat_NV12 =
      0, /**< Semi-Planar YUV [Y plane followed by interleaved UV plane]     */
  macVideoSurfaceFormat_P016 =
      1, /**< 16 bit Semi-Planar YUV [Y plane followed by interleaved UV plane].
              Can be used for 10 bit(6LSB bits 0), 12 bit (4LSB bits 0)      */
  macVideoSurfaceFormat_YUV444 =
      2, /**< Planar YUV [Y plane followed by U and V planes]                */
  macVideoSurfaceFormat_YUV444_16Bit =
      3, /**< 16 bit Planar YUV [Y plane followed by U and V planes].
              Can be used for 10 bit(6LSB bits 0), 12 bit (4LSB bits 0)      */
} macVideoSurfaceFormat;

/******************************************************************************************************************/
//! \enum macVideoDeinterlaceMode
//! Deinterlacing mode enums
//! These enums are used in MACVIDDECODECREATEINFO structure
//! Use macVideoDeinterlaceMode_Weave for progressive content and for content
//! that doesn't need deinterlacing macVideoDeinterlaceMode_Adaptive needs more
//! video memory than other DImodes
/******************************************************************************************************************/
typedef enum macVideoDeinterlaceMode_enum {
  macVideoDeinterlaceMode_Weave =
      0, /**< Weave both fields (no deinterlacing) */
  macVideoDeinterlaceMode_Bob, /**< Drop one field                       */
  macVideoDeinterlaceMode_Adaptive /**< Adaptive deinterlacing               */
} macVideoDeinterlaceMode;

/**************************************************************************************************************/
//! \enum macVideoChromaFormat
//! Chroma format enums
//! These enums are used in MACVIDDECODECREATEINFO and MACVIDDECODECAPS structures
/**************************************************************************************************************/
typedef enum macVideoChromaFormat_enum {
  macVideoChromaFormat_Monochrome = 0, /**< MonoChrome */
  macVideoChromaFormat_420, /**< YUV 4:2:0  */
  macVideoChromaFormat_422, /**< YUV 4:2:2  */
  macVideoChromaFormat_444 /**< YUV 4:4:4  */
} macVideoChromaFormat;

/*************************************************************************************************************/
//! \enum macVideoCreateFlags
//! Decoder flag enums to select preferred decode path
//! macVideoCreate_Default and macVideoCreate_PreferMACVID are most optimized,
//! use these whenever possible
/*************************************************************************************************************/
typedef enum macVideoCreateFlags_enum {
  macVideoCreate_Default =
      0x00, /**< Default operation mode: use dedicated video engines */
  macVideoCreate_PreferHIP = 0x01, /**< Use HIP-based decoder (requires valid
                                        vidLock object for multi-threading) */
  macVideoCreate_PreferDXVA = 0x02, /**< Go through DXVA internally if possible
                                        (requires D3D9 interop)             */
  macVideoCreate_PreferMACVID =
      0x04 /**< Use dedicated video engines directly */
} macVideoCreateFlags;

/*************************************************************************/
//! \enum macvidDecodeStatus
//! Decode status enums
//! These enums are used in MACVIDGETDECODESTATUS structure
/*************************************************************************/
typedef enum macvidDecodeStatus_enum {
  macvidDecodeStatus_Invalid = 0, // Decode status is not valid
  macvidDecodeStatus_InProgress = 1, // Decode is in progress
  macvidDecodeStatus_Success = 2, // Decode is completed without any errors
  // 3 to 7 enums are reserved for future use
  macvidDecodeStatus_Error =
      8, // Decode is completed with an error (error is not concealed)
  macvidDecodeStatus_Error_Concealed =
      9, // Decode is completed with an error and error is concealed
} macvidDecodeStatus;

/**************************************************************************************************************/
//! \struct MACVIDDECODECAPS;
//! This structure is used in macvidGetDecoderCaps API
/**************************************************************************************************************/
typedef struct _MACVIDDECODECAPS {
  macVideoCodec eCodecType; /**< IN: cudaVideoCodec_XXX */
  macVideoChromaFormat eChromaFormat; /**< IN: cudaVideoChromaFormat_XXX */
  unsigned int nBitDepthMinus8; /**< IN: The Value "BitDepth minus 8" */
  unsigned int reserved1[3]; /**< Reserved for future use - set to zero */

  unsigned char
      bIsSupported; /**< OUT: 1 if codec supported, 0 if not supported */
  unsigned char
      nNumNVDECs; /**< OUT: Number of NVDECs that can support IN params */
  unsigned short nOutputFormatMask; /**< OUT: each bit represents corresponding
                                       macVideoSurfaceFormat enum */
  unsigned int nMaxWidth; /**< OUT: Max supported coded width in pixels */
  unsigned int nMaxHeight; /**< OUT: Max supported coded height in pixels */
  unsigned int nMaxMBCount; /**< OUT: Max supported macroblock count
                                      CodedWidth*CodedHeight/256 must be <=
                               nMaxMBCount             */
  unsigned short nMinWidth; /**< OUT: Min supported coded width in pixels */
  unsigned short nMinHeight; /**< OUT: Min supported coded height in pixels */
  unsigned char
      bIsHistogramSupported; /**< OUT: 1 if Y component histogram output is
                                supported, 0 if not Note: histogram is computed
                                on original picture data before any
                                post-processing like scaling, cropping, etc. is
                                applied   */
  unsigned char nCounterBitDepth; /**< OUT: histogram counter bit depth */
  unsigned short nMaxHistogramBins; /**< OUT: Max number of histogram bins */
  unsigned int reserved3[10]; /**< Reserved for future use - set to zero */
} MACVIDDECODECAPS;


/**************************************************************************************************************/
//! \struct MACVIDDECODECREATEINFO
//! This structure is used in macvidCreateDecoder API
/**************************************************************************************************************/
typedef struct _MACVIDDECODECREATEINFO {
  unsigned long ulWidth; /**< IN: Coded sequence width in pixels */
  unsigned long ulHeight; /**< IN: Coded sequence height in pixels */
  unsigned long ulNumDecodeSurfaces; /**< IN: Maximum number of internal decode
                                        surfaces */
  macVideoCodec CodecType; /**< IN: cudaVideoCodec_XXX */
  macVideoChromaFormat ChromaFormat; /**< IN: cudaVideoChromaFormat_XXX */
  unsigned long ulCreationFlags; /**< IN: Decoder creation flags
                                    (cudaVideoCreateFlags_XXX) */
  unsigned long bitDepthMinus8; /**< IN: The value "BitDepth minus 8" */
  unsigned long
      ulIntraDecodeOnly; /**< IN: Set 1 only if video has all intra frames
                            (default value is 0). This will optimize video
                            memory for Intra frames only decoding. The support
                            is limited to specific codecs - H264, HEVC, VP9, the
                            flag will be ignored for codecs which are not
                            supported. However decoding might fail if the flag
                            is enabled in case of supported codecs for regular
                            bit streams having P and/or B frames.          */
  unsigned long ulMaxWidth; /**< IN: Coded sequence max width in pixels used
                               with reconfigure Decoder           */
  unsigned long ulMaxHeight; /**< IN: Coded sequence max height in pixels used
                                with reconfigure Decoder          */
  unsigned long Reserved1; /**< Reserved for future use - set to zero */

  /**
   * IN: area of the frame that should be displayed
   */
  struct {
    short left;
    short top;
    short right;
    short bottom;
  } display_area;

  macVideoSurfaceFormat OutputFormat; /**< IN: cudaVideoSurfaceFormat_XXX */
  macVideoDeinterlaceMode
      DeinterlaceMode; /**< IN: cudaVideoDeinterlaceMode_XXX */
  unsigned long ulTargetWidth; /**< IN: Post-processed output width (Should be
                                  aligned to 2)           */
  unsigned long ulTargetHeight; /**< IN: Post-processed output height (Should be
                                   aligned to 2)          */
  unsigned long ulNumOutputSurfaces; /**< IN: Maximum number of output surfaces
                                        simultaneously mapped        */
  MACvideoctxlock vidLock; /**< IN: If non-NULL, context lock used for
                             synchronizing ownership of the cuda context. Needed
                             for macVideoCreate_PreferHIP decode     */

  /**
   * IN: target rectangle in the output frame (for aspect ratio conversion)
   * if a null rectangle is specified, {0,0,ulTargetWidth,ulTargetHeight} will
   * be used
   */
  struct {
    short left;
    short top;
    short right;
    short bottom;
  } target_rect;

  unsigned long
      enableHistogram; /**< IN: enable histogram output, if supported */
  unsigned long Reserved2[4]; /**< Reserved for future use - set to zero */
} MACVIDDECODECREATEINFO;

/*********************************************************/
//! \struct MACVIDH264DPBENTRY
//! H.264 DPB entry
//! This structure is used in MACVIDH264PICPARAMS structure
/*********************************************************/
typedef struct _MACVIDH264DPBENTRY {
  int PicIdx; /**< picture index of reference frame */
  int FrameIdx; /**< frame_num(short-term) or LongTermFrameIdx(long-term) */
  int is_long_term; /**< 0=short term reference, 1=long term reference */
  int not_existing; /**< non-existing reference frame (corresponding PicIdx
                       should be set to -1) */
  int used_for_reference; /**< 0=unused, 1=top_field, 2=bottom_field,
                             3=both_fields                    */
  int FieldOrderCnt[2]; /**< field order count of top and bottom fields */
} MACVIDH264DPBENTRY;


/************************************************************/
//! \struct MACVIDH264MVCEXT
//! H.264 MVC picture parameters ext
//! This structure is used in MACVIDH264PICPARAMS structure
/************************************************************/
typedef struct _MACVIDH264MVCEXT {
  int num_views_minus1; /**< Max number of coded views minus 1 in video : Range
                           - 0 to 1023              */
  int view_id; /**< view identifier */
  unsigned char
      inter_view_flag; /**< 1 if used for inter-view prediction, 0 if not */
  unsigned char num_inter_view_refs_l0; /**< number of inter-view ref pics in
                                           RefPicList0 */
  unsigned char num_inter_view_refs_l1; /**< number of inter-view ref pics in
                                           RefPicList1 */
  unsigned char MVCReserved8Bits; /**< Reserved bits */
  int InterViewRefsL0[16]; /**< view id of the i-th view component for
                              inter-view prediction in RefPicList0 */
  int InterViewRefsL1[16]; /**< view id of the i-th view component for
                              inter-view prediction in RefPicList1 */
} MACVIDH264MVCEXT;


/*********************************************************/
//! \struct MACVIDH264SVCEXT
//! H.264 SVC picture parameters ext
//! This structure is used in MACVIDH264PICPARAMS structure
/*********************************************************/
typedef struct _MACVIDH264SVCEXT {
  unsigned char profile_idc;
  unsigned char level_idc;
  unsigned char DQId;
  unsigned char DQIdMax;
  unsigned char disable_inter_layer_deblocking_filter_idc;
  unsigned char ref_layer_chroma_phase_y_plus1;
  signed char inter_layer_slice_alpha_c0_offset_div2;
  signed char inter_layer_slice_beta_offset_div2;

  unsigned short DPBEntryValidFlag;
  unsigned char inter_layer_deblocking_filter_control_present_flag;
  unsigned char extended_spatial_scalability_idc;
  unsigned char adaptive_tcoeff_level_prediction_flag;
  unsigned char slice_header_restriction_flag;
  unsigned char chroma_phase_x_plus1_flag;
  unsigned char chroma_phase_y_plus1;

  unsigned char tcoeff_level_prediction_flag;
  unsigned char constrained_intra_resampling_flag;
  unsigned char ref_layer_chroma_phase_x_plus1_flag;
  unsigned char store_ref_base_pic_flag;
  unsigned char Reserved8BitsA;
  unsigned char Reserved8BitsB;

  short scaled_ref_layer_left_offset;
  short scaled_ref_layer_top_offset;
  short scaled_ref_layer_right_offset;
  short scaled_ref_layer_bottom_offset;
  unsigned short Reserved16Bits;
  struct _MACVIDPICPARAMS*
      pNextLayer; /**< Points to the picparams for the next layer to be decoded.
                       Linked list ends at the target layer. */
  int bRefBaseLayer; /**< whether to store ref base pic */
} MACVIDH264SVCEXT;

/******************************************************/
//! \struct MACVIDH264PICPARAMS
//! H.264 picture parameters
//! This structure is used in MACVIDPICPARAMS structure
/******************************************************/
typedef struct _MACVIDH264PICPARAMS {
  // SPS
  int log2_max_frame_num_minus4;
  int pic_order_cnt_type;
  int log2_max_pic_order_cnt_lsb_minus4;
  int delta_pic_order_always_zero_flag;
  int frame_mbs_only_flag;
  int direct_8x8_inference_flag;
  int num_ref_frames; // NOTE: shall meet level 4.1 restrictions
  unsigned char residual_colour_transform_flag;
  unsigned char bit_depth_luma_minus8; // Must be 0 (only 8-bit supported)
  unsigned char bit_depth_chroma_minus8; // Must be 0 (only 8-bit supported)
  unsigned char qpprime_y_zero_transform_bypass_flag;
  // PPS
  int entropy_coding_mode_flag;
  int pic_order_present_flag;
  int num_ref_idx_l0_active_minus1;
  int num_ref_idx_l1_active_minus1;
  int weighted_pred_flag;
  int weighted_bipred_idc;
  int pic_init_qp_minus26;
  int deblocking_filter_control_present_flag;
  int redundant_pic_cnt_present_flag;
  int transform_8x8_mode_flag;
  int MbaffFrameFlag;
  int constrained_intra_pred_flag;
  int chroma_qp_index_offset;
  int second_chroma_qp_index_offset;
  int ref_pic_flag;
  int frame_num;
  int CurrFieldOrderCnt[2];
  // DPB
  MACVIDH264DPBENTRY dpb[16]; // List of reference frames within the DPB
  // Quantization Matrices (raster-order)
  unsigned char WeightScale4x4[6][16];
  unsigned char WeightScale8x8[2][64];
  // FMO/ASO
  unsigned char fmo_aso_enable;
  unsigned char num_slice_groups_minus1;
  unsigned char slice_group_map_type;
  signed char pic_init_qs_minus26;
  unsigned int slice_group_change_rate_minus1;

  union {
    unsigned long long slice_group_map_addr;
    const unsigned char* pMb2SliceGroupMap;
  } fmo;

  unsigned int Reserved[12];

  // SVC/MVC
  union {
    MACVIDH264MVCEXT mvcext;
    MACVIDH264SVCEXT svcext;
  };
} MACVIDH264PICPARAMS;

/********************************************************/
//! \struct MACVIDMPEG2PICPARAMS
//! MPEG-2 picture parameters
//! This structure is used in MACVIDPICPARAMS structure
/********************************************************/
typedef struct _MACVIDMPEG2PICPARAMS {
  int ForwardRefIdx; // Picture index of forward reference (P/B-frames)
  int BackwardRefIdx; // Picture index of backward reference (B-frames)
  int picture_coding_type;
  int full_pel_forward_vector;
  int full_pel_backward_vector;
  int f_code[2][2];
  int intra_dc_precision;
  int frame_pred_frame_dct;
  int concealment_motion_vectors;
  int q_scale_type;
  int intra_vlc_format;
  int alternate_scan;
  int top_field_first;
  // Quantization matrices (raster order)
  unsigned char QuantMatrixIntra[64];
  unsigned char QuantMatrixInter[64];
} MACVIDMPEG2PICPARAMS;


// MPEG-4 has VOP types instead of Picture types
#define I_VOP 0
#define P_VOP 1
#define B_VOP 2
#define S_VOP 3

/*******************************************************/
//! \struct MACVIDMPEG4PICPARAMS
//! MPEG-4 picture parameters
//! This structure is used in MACVIDPICPARAMS structure
/*******************************************************/
typedef struct _MACVIDMPEG4PICPARAMS {
  int ForwardRefIdx; // Picture index of forward reference (P/B-frames)
  int BackwardRefIdx; // Picture index of backward reference (B-frames)
  // VOL
  int video_object_layer_width;
  int video_object_layer_height;
  int vop_time_increment_bitcount;
  int top_field_first;
  int resync_marker_disable;
  int quant_type;
  int quarter_sample;
  int short_video_header;
  int divx_flags;
  // VOP
  int vop_coding_type;
  int vop_coded;
  int vop_rounding_type;
  int alternate_vertical_scan_flag;
  int interlaced;
  int vop_fcode_forward;
  int vop_fcode_backward;
  int trd[2];
  int trb[2];
  // Quantization matrices (raster order)
  unsigned char QuantMatrixIntra[64];
  unsigned char QuantMatrixInter[64];
  int gmc_enabled;
} MACVIDMPEG4PICPARAMS;

/********************************************************/
//! \struct MACVIDVC1PICPARAMS
//! VC1 picture parameters
//! This structure is used in MACVIDPICPARAMS structure
/********************************************************/
typedef struct _MACVIDVC1PICPARAMS {
  int ForwardRefIdx; /**< Picture index of forward reference (P/B-frames) */
  int BackwardRefIdx; /**< Picture index of backward reference (B-frames)  */
  int FrameWidth; /**< Actual frame width                              */
  int FrameHeight; /**< Actual frame height                             */
  // PICTURE
  int intra_pic_flag; /**< Set to 1 for I,BI frames */
  int ref_pic_flag; /**< Set to 1 for I,P frames  */
  int progressive_fcm; /**< Progressive frame        */
  // SEQUENCE
  int profile;
  int postprocflag;
  int pulldown;
  int interlace;
  int tfcntrflag;
  int finterpflag;
  int psf;
  int multires;
  int syncmarker;
  int rangered;
  int maxbframes;
  // ENTRYPOINT
  int panscan_flag;
  int refdist_flag;
  int extended_mv;
  int dquant;
  int vstransform;
  int loopfilter;
  int fastuvmc;
  int overlap;
  int quantizer;
  int extended_dmv;
  int range_mapy_flag;
  int range_mapy;
  int range_mapuv_flag;
  int range_mapuv;
  int rangeredfrm; // range reduction state
} MACVIDVC1PICPARAMS;

/***********************************************************/
//! \struct MACVIDJPEGPICPARAMS
//! JPEG picture parameters
//! This structure is used in MACVIDPICPARAMS structure
/***********************************************************/
typedef struct _MACVIDJPEGPICPARAMS
{
    unsigned char numComponents;
    unsigned char bitDepth;
    unsigned char quantizationTableSelector[4];
    unsigned int scanOffset[4];
    unsigned int scanSize[4];

    unsigned short restartInterval;
    unsigned char componentIdentifier[4];

    unsigned char hasQMatrix;
    unsigned char hasHuffman;
    unsigned short quantvals[4][64];

    unsigned char bits_ac[4][16];
    unsigned char table_ac[4][256]; // there can only be max of 162 ac symbols

    unsigned char bits_dc[4][16];
    unsigned char table_dc[4][256];  // there can only be max of 12 dc symbols
} MACVIDJPEGPICPARAMS;


/*******************************************************/
//! \struct MACVIDHEVCPICPARAMS
//! HEVC picture parameters
//! This structure is used in MACVIDPICPARAMS structure
/*******************************************************/
typedef struct _MACVIDHEVCPICPARAMS {
  // sps
  int pic_width_in_luma_samples;
  int pic_height_in_luma_samples;
  unsigned char log2_min_luma_coding_block_size_minus3;
  unsigned char log2_diff_max_min_luma_coding_block_size;
  unsigned char log2_min_transform_block_size_minus2;
  unsigned char log2_diff_max_min_transform_block_size;
  unsigned char pcm_enabled_flag;
  unsigned char log2_min_pcm_luma_coding_block_size_minus3;
  unsigned char log2_diff_max_min_pcm_luma_coding_block_size;
  unsigned char pcm_sample_bit_depth_luma_minus1;

  unsigned char pcm_sample_bit_depth_chroma_minus1;
  unsigned char pcm_loop_filter_disabled_flag;
  unsigned char strong_intra_smoothing_enabled_flag;
  unsigned char max_transform_hierarchy_depth_intra;
  unsigned char max_transform_hierarchy_depth_inter;
  unsigned char amp_enabled_flag;
  unsigned char separate_colour_plane_flag;
  unsigned char log2_max_pic_order_cnt_lsb_minus4;

  unsigned char num_short_term_ref_pic_sets;
  unsigned char long_term_ref_pics_present_flag;
  unsigned char num_long_term_ref_pics_sps;
  unsigned char sps_temporal_mvp_enabled_flag;
  unsigned char sample_adaptive_offset_enabled_flag;
  unsigned char scaling_list_enable_flag;
  unsigned char IrapPicFlag;
  unsigned char IdrPicFlag;

  unsigned char bit_depth_luma_minus8;
  unsigned char bit_depth_chroma_minus8;
  // sps/pps extension fields
  unsigned char log2_max_transform_skip_block_size_minus2;
  unsigned char log2_sao_offset_scale_luma;
  unsigned char log2_sao_offset_scale_chroma;
  unsigned char high_precision_offsets_enabled_flag;
  unsigned char reserved1[10];

  // pps
  unsigned char dependent_slice_segments_enabled_flag;
  unsigned char slice_segment_header_extension_present_flag;
  unsigned char sign_data_hiding_enabled_flag;
  unsigned char cu_qp_delta_enabled_flag;
  unsigned char diff_cu_qp_delta_depth;
  signed char init_qp_minus26;
  signed char pps_cb_qp_offset;
  signed char pps_cr_qp_offset;

  unsigned char constrained_intra_pred_flag;
  unsigned char weighted_pred_flag;
  unsigned char weighted_bipred_flag;
  unsigned char transform_skip_enabled_flag;
  unsigned char transquant_bypass_enabled_flag;
  unsigned char entropy_coding_sync_enabled_flag;
  unsigned char log2_parallel_merge_level_minus2;
  unsigned char num_extra_slice_header_bits;

  unsigned char loop_filter_across_tiles_enabled_flag;
  unsigned char loop_filter_across_slices_enabled_flag;
  unsigned char output_flag_present_flag;
  unsigned char num_ref_idx_l0_default_active_minus1;
  unsigned char num_ref_idx_l1_default_active_minus1;
  unsigned char lists_modification_present_flag;
  unsigned char cabac_init_present_flag;
  unsigned char pps_slice_chroma_qp_offsets_present_flag;

  unsigned char deblocking_filter_override_enabled_flag;
  unsigned char pps_deblocking_filter_disabled_flag;
  signed char pps_beta_offset_div2;
  signed char pps_tc_offset_div2;
  unsigned char tiles_enabled_flag;
  unsigned char uniform_spacing_flag;
  unsigned char num_tile_columns_minus1;
  unsigned char num_tile_rows_minus1;

  unsigned short column_width_minus1[21];
  unsigned short row_height_minus1[21];

  // sps and pps extension HEVC-main 444
  unsigned char sps_range_extension_flag;
  unsigned char transform_skip_rotation_enabled_flag;
  unsigned char transform_skip_context_enabled_flag;
  unsigned char implicit_rdpcm_enabled_flag;

  unsigned char explicit_rdpcm_enabled_flag;
  unsigned char extended_precision_processing_flag;
  unsigned char intra_smoothing_disabled_flag;
  unsigned char persistent_rice_adaptation_enabled_flag;

  unsigned char cabac_bypass_alignment_enabled_flag;
  unsigned char pps_range_extension_flag;
  unsigned char cross_component_prediction_enabled_flag;
  unsigned char chroma_qp_offset_list_enabled_flag;

  unsigned char diff_cu_chroma_qp_offset_depth;
  unsigned char chroma_qp_offset_list_len_minus1;
  signed char cb_qp_offset_list[6];

  signed char cr_qp_offset_list[6];
  unsigned char reserved2[2];

  unsigned int reserved3[8];

  // RefPicSets
  int NumBitsForShortTermRPSInSlice;
  int NumDeltaPocsOfRefRpsIdx;
  int NumPocTotalCurr;
  int NumPocStCurrBefore;
  int NumPocStCurrAfter;
  int NumPocLtCurr;
  int CurrPicOrderCntVal;
  int RefPicIdx[16]; // [refpic] Indices of valid reference pictures (-1 if
                     // unused for reference)
  int PicOrderCntVal[16]; // [refpic]
  unsigned char IsLongTerm[16]; // [refpic] 0=not a long-term reference,
                                // 1=long-term reference
  unsigned char
      RefPicSetStCurrBefore[8]; // [0..NumPocStCurrBefore-1] -> refpic (0..15)
  unsigned char
      RefPicSetStCurrAfter[8]; // [0..NumPocStCurrAfter-1] -> refpic (0..15)
  unsigned char RefPicSetLtCurr[8]; // [0..NumPocLtCurr-1] -> refpic (0..15)
  unsigned char RefPicSetInterLayer0[8];
  unsigned char RefPicSetInterLayer1[8];
  unsigned int reserved4[12];

  // scaling lists (diag order)
  unsigned char ScalingList4x4[6][16]; // [matrixId][i]
  unsigned char ScalingList8x8[6][64]; // [matrixId][i]
  unsigned char ScalingList16x16[6][64]; // [matrixId][i]
  unsigned char ScalingList32x32[2][64]; // [matrixId][i]
  unsigned char ScalingListDCCoeff16x16[6]; // [matrixId]
  unsigned char ScalingListDCCoeff32x32[2]; // [matrixId]
} MACVIDHEVCPICPARAMS;

/***********************************************************/
//! \struct MACVIDVP8PICPARAMS
//! VP8 picture parameters
//! This structure is used in MACVIDPICPARAMS structure
/***********************************************************/
typedef struct _MACVIDVP8PICPARAMS {
  int width;
  int height;
  unsigned int first_partition_size;
  // Frame Indexes
  unsigned char LastRefIdx;
  unsigned char GoldenRefIdx;
  unsigned char AltRefIdx;

  union {
    struct {
      unsigned char frame_type : 1; /**< 0 = KEYFRAME, 1 = INTERFRAME  */
      unsigned char version : 3;
      unsigned char show_frame : 1;
      unsigned char
          update_mb_segmentation_data : 1; /**< Must be 0 if segmentation is not
                                              enabled */
      unsigned char Reserved2Bits : 2;
    } vp8_frame_tag;

    unsigned char wFrameTagFlags;
  };

  unsigned char Reserved1[4];
  unsigned int Reserved2[3];
} MACVIDVP8PICPARAMS;

/***********************************************************/
//! \struct MACVIDVP9PICPARAMS
//! VP9 picture parameters
//! This structure is used in MACVIDPICPARAMS structure
/***********************************************************/
typedef struct _MACVIDVP9PICPARAMS {
  unsigned int width;
  unsigned int height;

  // Frame Indices
  unsigned char LastRefIdx;
  unsigned char GoldenRefIdx;
  unsigned char AltRefIdx;
  unsigned char colorSpace;

  unsigned short profile : 3;
  unsigned short frameContextIdx : 2;
  unsigned short frameType : 1;
  unsigned short showFrame : 1;
  unsigned short errorResilient : 1;
  unsigned short frameParallelDecoding : 1;
  unsigned short subSamplingX : 1;
  unsigned short subSamplingY : 1;
  unsigned short intraOnly : 1;
  unsigned short allow_high_precision_mv : 1;
  unsigned short refreshEntropyProbs : 1;
  unsigned short reserved2Bits : 2;

  unsigned short reserved16Bits;

  unsigned char refFrameSignBias[4];

  unsigned char bitDepthMinus8Luma;
  unsigned char bitDepthMinus8Chroma;
  unsigned char loopFilterLevel;
  unsigned char loopFilterSharpness;

  unsigned char modeRefLfEnabled;
  unsigned char log2_tile_columns;
  unsigned char log2_tile_rows;

  unsigned char segmentEnabled : 1;
  unsigned char segmentMapUpdate : 1;
  unsigned char segmentMapTemporalUpdate : 1;
  unsigned char segmentFeatureMode : 1;
  unsigned char reserved4Bits : 4;

  unsigned char segmentFeatureEnable[8][4];
  short segmentFeatureData[8][4];
  unsigned char mb_segment_tree_probs[7];
  unsigned char segment_pred_probs[3];
  unsigned char reservedSegment16Bits[2];

  int qpYAc;
  int qpYDc;
  int qpChDc;
  int qpChAc;

  unsigned int activeRefIdx[3];
  unsigned int resetFrameContext;
  unsigned int mcomp_filter_type;
  unsigned int mbRefLfDelta[4];
  unsigned int mbModeLfDelta[2];
  unsigned int frameTagSize;
  unsigned int offsetToDctParts;
  unsigned int reserved128Bits[4];

} MACVIDVP9PICPARAMS;

/***********************************************************/
//! \struct MACVIDAV1PICPARAMS
//! AV1 picture parameters
//! This structure is used in MACVIDPICPARAMS structure
/***********************************************************/
typedef struct _MACVIDAV1PICPARAMS {
  unsigned int
      width; // coded width, if superres enabled then it is upscaled width
  unsigned int height; // coded height
  unsigned int frame_offset; // defined as order_hint in AV1 specification
  int decodePicIdx; // decoded output pic index, if film grain enabled, it will
                    // keep decoded (without film grain) output It can be used
                    // as reference frame for future frames

  // sequence header
  unsigned int profile : 3; // 0 = profile0, 1 = profile1, 2 = profile2
  unsigned int
      use_128x128_superblock : 1; // superblock size 0:64x64, 1: 128x128
  unsigned int
      subsampling_x : 1; // (subsampling_x, _y) 1,1 = 420, 1,0 = 422, 0,0 = 444
  unsigned int subsampling_y : 1;
  unsigned int mono_chrome : 1; // for monochrome content, mono_chrome = 1 and
                                // (subsampling_x, _y) should be 1,1
  unsigned int bit_depth_minus8 : 4; // bit depth minus 8
  unsigned int enable_filter_intra : 1; // tool enable in seq level, 0 : disable
                                        // 1: frame header control
  unsigned int enable_intra_edge_filter : 1; // intra edge filtering process, 0
                                             // : disable 1: enabled
  unsigned int
      enable_interintra_compound : 1; // interintra, 0 : not present 1: present
  unsigned int
      enable_masked_compound : 1; // 1: mode info for inter blocks may contain
                                  // the syntax element compound_type. 0: syntax
                                  // element compound_type will not be present
  unsigned int enable_dual_filter : 1; // vertical and horiz filter selection,
                                       // 1: enable and 0: disable
  unsigned int enable_order_hint : 1; // order hint, and related tools, 1:
                                      // enable and 0: disable
  unsigned int order_hint_bits_minus1 : 3; // is used to compute OrderHintBits
  unsigned int
      enable_jnt_comp : 1; // joint compound modes, 1: enable and 0: disable
  unsigned int enable_superres : 1; // superres in seq level, 0 : disable 1:
                                    // frame level control
  unsigned int enable_cdef : 1; // cdef filtering in seq level, 0 : disable 1:
                                // frame level control
  unsigned int
      enable_restoration : 1; // loop restoration filtering in seq level, 0 :
                              // disable 1: frame level control
  unsigned int enable_fgs : 1; // defined as film_grain_params_present in AV1
                               // specification
  unsigned int reserved0_7bits : 7; // reserved bits; must be set to 0

  // frame header
  unsigned int
      frame_type : 2; // 0:Key frame, 1:Inter frame, 2:intra only, 3:s-frame
  unsigned int show_frame : 1; // show_frame = 1 implies that frame should be
                               // immediately output once decoded
  unsigned int disable_cdf_update : 1; // CDF update during symbol decoding, 1:
                                       // disabled, 0: enabled
  unsigned int allow_screen_content_tools : 1; // 1: intra blocks may use
                                               // palette encoding, 0: palette
                                               // encoding is never used
  unsigned int force_integer_mv : 1; // 1: motion vectors will always be
                                     // integers, 0: can contain fractional bits
  unsigned int coded_denom : 3; // coded_denom of the superres scale as
                                // specified in AV1 specification
  unsigned int allow_intrabc : 1; // 1: intra block copy may be used, 0: intra
                                  // block copy is not allowed
  unsigned int allow_high_precision_mv : 1; // 1/8 precision mv enable
  unsigned int
      interp_filter : 3; // interpolation filter. Refer to section 6.8.9 of the
                         // AV1 specification Version 1.0.0 with Errata 1
  unsigned int
      switchable_motion_mode : 1; // defined as is_motion_mode_switchable in AV1
                                  // specification
  unsigned int use_ref_frame_mvs : 1; // 1: current frame can use the previous
                                      // frame mv information, 0: will not use.
  unsigned int disable_frame_end_update_cdf : 1; // 1: indicates that the end of
                                                 // frame CDF update is disabled
  unsigned int delta_q_present : 1; // quantizer index delta values are present
                                    // in the block level
  unsigned int delta_q_res : 2; // left shift which should be applied to decoded
                                // quantizer index delta values
  unsigned int using_qmatrix : 1; // 1: quantizer matrix will be used to compute
                                  // quantizers
  unsigned int coded_lossless : 1; // 1: all segments use lossless coding
  unsigned int use_superres : 1; // 1: superres enabled for frame
  unsigned int tx_mode : 2; // 0: ONLY4x4,1:LARGEST,2:SELECT
  unsigned int reference_mode : 1; // 0: SINGLE, 1: SELECT
  unsigned int
      allow_warped_motion : 1; // 1: allow_warped_motion may be present, 0:
                               // allow_warped_motion will not be present
  unsigned int
      reduced_tx_set : 1; // 1: frame is restricted to subset of the full set of
                          // transform types, 0: no such restriction
  unsigned int skip_mode : 1; // 1: most of the mode info is skipped, 0: mode
                              // info is not skipped
  unsigned int reserved1_3bits : 3; // reserved bits; must be set to 0

  // tiling info
  unsigned int
      num_tile_cols : 8; // number of tiles across the frame., max is 64
  unsigned int num_tile_rows : 8; // number of tiles down the frame., max is 64
  unsigned int context_update_tile_id : 16; // specifies which tile to use for
                                            // the CDF update
  unsigned short tile_widths[64]; // Width of each column in superblocks
  unsigned short tile_heights[64]; // height of each row in superblocks

  // CDEF - refer to section 6.10.14 of the AV1 specification Version 1.0.0 with
  // Errata 1
  unsigned char cdef_damping_minus_3 : 2; // controls the amount of damping in
                                          // the deringing filter
  unsigned char cdef_bits : 2; // the number of bits needed to specify which
                               // CDEF filter to apply
  unsigned char reserved2_4bits : 4; // reserved bits; must be set to 0
  unsigned char
      cdef_y_strength[8]; // 0-3 bits: y_pri_strength, 4-7 bits y_sec_strength
  unsigned char cdef_uv_strength[8]; // 0-3 bits: uv_pri_strength, 4-7 bits
                                     // uv_sec_strength

  // SkipModeFrames
  unsigned char SkipModeFrame0 : 4; // specifies the frames to use for compound
                                    // prediction when skip_mode is equal to 1.
  unsigned char SkipModeFrame1 : 4;

  // qp information - refer to section 6.8.11 of the AV1 specification
  // Version 1.0.0 with Errata 1
  unsigned char base_qindex; // indicates the base frame qindex. Defined as
                             // base_q_idx in AV1 specification
  char qp_y_dc_delta_q; // indicates the Y DC quantizer relative to base_q_idx.
                        // Defined as DeltaQYDc in AV1 specification
  char qp_u_dc_delta_q; // indicates the U DC quantizer relative to base_q_idx.
                        // Defined as DeltaQUDc in AV1 specification
  char qp_v_dc_delta_q; // indicates the V DC quantizer relative to base_q_idx.
                        // Defined as DeltaQVDc in AV1 specification
  char qp_u_ac_delta_q; // indicates the U AC quantizer relative to base_q_idx.
                        // Defined as DeltaQUAc in AV1 specification
  char qp_v_ac_delta_q; // indicates the V AC quantizer relative to base_q_idx.
                        // Defined as DeltaQVAc in AV1 specification
  unsigned char qm_y; // specifies the level in the quantizer matrix that should
                      // be used for luma plane decoding
  unsigned char qm_u; // specifies the level in the quantizer matrix that should
                      // be used for chroma U plane decoding
  unsigned char qm_v; // specifies the level in the quantizer matrix that should
                      // be used for chroma V plane decoding

  // segmentation - refer to section 6.8.13 of the AV1 specification
  // Version 1.0.0 with Errata 1
  unsigned char segmentation_enabled : 1; // 1 indicates that this frame makes
                                          // use of the segmentation tool
  unsigned char
      segmentation_update_map : 1; // 1 indicates that the segmentation map are
                                   // updated during the decoding of this frame
  unsigned char
      segmentation_update_data : 1; // 1 indicates that new parameters are about
                                    // to be specified for each segment
  unsigned char
      segmentation_temporal_update : 1; // 1 indicates that the updates to the
                                        // segmentation map are coded relative
                                        // to the existing segmentation map
  unsigned char reserved3_4bits : 4; // reserved bits; must be set to 0
  short segmentation_feature_data[8][8]; // specifies the feature data for a
                                         // segment feature
  unsigned char
      segmentation_feature_mask[8]; // indicates that the corresponding feature
                                    // is unused or feature value is coded

  // loopfilter - refer to section 6.8.10 of the AV1 specification Version 1.0.0
  // with Errata 1
  unsigned char loop_filter_level[2]; // contains loop filter strength values
  unsigned char loop_filter_level_u; // loop filter strength value of U plane
  unsigned char loop_filter_level_v; // loop filter strength value of V plane
  unsigned char loop_filter_sharpness; // indicates the sharpness level
  char loop_filter_ref_deltas[8]; // contains the adjustment needed for the
                                  // filter level based on the chosen reference
                                  // frame
  char loop_filter_mode_deltas[2]; // contains the adjustment needed for the
                                   // filter level based on the chosen mode
  unsigned char
      loop_filter_delta_enabled : 1; // indicates that the filter level depends
                                     // on the mode and reference frame used to
                                     // predict a block
  unsigned char
      loop_filter_delta_update : 1; // indicates that additional syntax elements
                                    // are present that specify which mode and
                                    // reference frame deltas are to be updated
  unsigned char delta_lf_present : 1; // specifies whether loop filter delta
                                      // values are present in the block level
  unsigned char delta_lf_res : 2; // specifies the left shift to apply to the
                                  // decoded loop filter values
  unsigned char
      delta_lf_multi : 1; // separate loop filter deltas for Hy,Vy,U,V edges
  unsigned char reserved4_2bits : 2; // reserved bits; must be set to 0

  // restoration - refer to section 6.10.15 of the AV1 specification
  // Version 1.0.0 with Errata 1
  unsigned char lr_unit_size[3]; // specifies the size of loop restoration
                                 // units: 0: 32, 1: 64, 2: 128, 3: 256
  unsigned char lr_type[3]; // used to compute FrameRestorationType

  // reference frames
  unsigned char primary_ref_frame; // specifies which reference frame contains
                                   // the CDF values and other state that should
                                   // be loaded at the start of the frame
  unsigned char ref_frame_map[8]; // frames in dpb that can be used as reference
                                  // for current or future frames

  unsigned char temporal_layer_id : 4; // temporal layer id
  unsigned char spatial_layer_id : 4; // spatial layer id

  unsigned char reserved5_32bits[4]; // reserved bits; must be set to 0

  // ref frame list
  struct {
    unsigned int width;
    unsigned int height;
    unsigned char index;
    unsigned char reserved24Bits[3]; // reserved bits; must be set to 0
  } ref_frame[7]; // frames used as reference frame for current frame.

  // global motion
  struct {
    unsigned char invalid : 1;
    unsigned char wmtype : 2; // defined as GmType in AV1 specification
    unsigned char reserved5Bits : 5; // reserved bits; must be set to 0
    char reserved24Bits[3]; // reserved bits; must be set to 0
    int wmmat[6]; // defined as gm_params[] in AV1 specification
  } global_motion[7]; // global motion params for reference frames

  // film grain params - refer to section 6.8.20 of the AV1 specification
  // Version 1.0.0 with Errata 1
  unsigned short apply_grain : 1;
  unsigned short overlap_flag : 1;
  unsigned short scaling_shift_minus8 : 2;
  unsigned short chroma_scaling_from_luma : 1;
  unsigned short ar_coeff_lag : 2;
  unsigned short ar_coeff_shift_minus6 : 2;
  unsigned short grain_scale_shift : 2;
  unsigned short clip_to_restricted_range : 1;
  unsigned short reserved6_4bits : 4; // reserved bits; must be set to 0
  unsigned char num_y_points;
  unsigned char scaling_points_y[14][2];
  unsigned char num_cb_points;
  unsigned char scaling_points_cb[10][2];
  unsigned char num_cr_points;
  unsigned char scaling_points_cr[10][2];
  unsigned char reserved7_8bits; // reserved bits; must be set to 0
  unsigned short random_seed;
  short ar_coeffs_y[24];
  short ar_coeffs_cb[25];
  short ar_coeffs_cr[25];
  unsigned char cb_mult;
  unsigned char cb_luma_mult;
  short cb_offset;
  unsigned char cr_mult;
  unsigned char cr_luma_mult;
  short cr_offset;

  int reserved[7]; // reserved bits; must be set to 0
} MACVIDAV1PICPARAMS;

/***********************************************************/
//! \struct MACVIDAVS2PICPARAMS
//! AVS2 picture parameters
//! This structure is used in MACVIDPICPARAMS structure
/***********************************************************/
typedef struct _MACVIDAVS2PICPARAMS
{
    // sequence header
    int profile_id;
    int level_id;
    unsigned int progressive_sequence;
    unsigned int is_field_sequence;
    int horizontal_size;
    int vertical_size;
    int chroma_format;
    int output_bit_depth;
    int sample_bit_depth;
    int aspect_ratio_information;
    int frame_rate_code;
    int bit_rate_lower;
    int bit_rate_upper;
    unsigned int low_delay;
    unsigned int temporal_id_exist_flag;
    int lcu_size_in_bit;
    unsigned int weight_quant_enable_flag;
    unsigned int load_seq_weight_quant_data_flag;
    unsigned int background_picture_enable;
    unsigned int b_dmh_enabled;
    unsigned int b_mhpskip_enabled;
    unsigned int dhp_enabled;
    unsigned int wsm_enabled;
    unsigned int inter_amp_enable;
    unsigned int useNSQT;
    unsigned int useSDIP;
    unsigned int b_secT_enabled;
    unsigned int sao_enable;
    unsigned int alf_enable;
    unsigned int b_pmvr_enabled;
    unsigned int bcbr_enable;
    int picture_reorder_delay;
    unsigned int cross_slice_loop_filter;
    short seq_wq_matrix[2][64];

    // picture header
    int type;
    int typeb;
    unsigned int time_code_flag;
    int time_code;
    unsigned int background_picture_flag;
    unsigned int background_picture_output_flag;
    unsigned int background_pred_flag;
    unsigned int background_reference_enable;
    int coding_order;
    int temporal_id;
    int displaydelay;
    unsigned int progressive_frame;
    unsigned int picture_structure;
    unsigned int top_field_first;
    unsigned int repeat_first_field;
    unsigned int is_top_field;
    unsigned int fixed_picture_qp;
    int picture_qp;
    unsigned int random_access_decodable_flag;
    unsigned int loop_filter_disable;
    int alpha_c_offset;
    int beta_offset;
    int chroma_quant_param_delta_u;
    int chroma_quant_param_delta_v;
    unsigned int pic_weight_quant_enable_flag;
    int pic_weight_quant_data_index;
    unsigned int mb_adapt_wq_disable;
    int weighting_quant_param;
    int weighting_quant_model;
    int quant_param_undetail[6];
    int quant_param_detail[6];
    int wq_matrix[2][64];

    // alf
    int alf_flag[3];
    int alf_y_filters;
    unsigned int alf_table[8];
    unsigned int alf_coeff_y[16][16];
    unsigned int alf_coeff_u[16];
    unsigned int alf_coeff_v[16];

    // reference management
    int poc;
    int qp_offset;
    int num_of_ref;
    int referd_by_others;
    int ref_pic[7];
    int predict;
    int deltaRPS;
    int num_to_remove;
    int remove_pic[7];
} MACVIDAVS2PICPARAMS;

/******************************************************************************************/
//! \struct MACVIDPICPARAMS
//! Picture parameters for decoding
//! This structure is used in macvidDecodePicture API
//! IN  for macvidDecodePicture
/******************************************************************************************/
typedef struct _MACVIDPICPARAMS {
  int PicWidthInMbs; /**< IN: Coded frame size in macroblocks */
  int FrameHeightInMbs; /**< IN: Coded frame height in macroblocks */
  int CurrPicIdx; /**< IN: Output index of the current picture */
  int field_pic_flag; /**< IN: 0=frame picture, 1=field picture */
  int bottom_field_flag; /**< IN: 0=top field, 1=bottom field (ignored if
                            field_pic_flag=0) */
  int second_field; /**< IN: Second field of a complementary field pair */
  // Bitstream data
  unsigned int
      nBitstreamDataLen; /**< IN: Number of bytes in bitstream data buffer */
  const unsigned char* pBitstreamData; /**< IN: Ptr to bitstream data for this
                                          picture (slice-layer)      */
  unsigned int nNumSlices; /**< IN: Number of slices in this picture */
  const unsigned int*
      pSliceDataOffsets; /**< IN: nNumSlices entries, contains offset of each
                            slice within the bitstream data buffer */
  int ref_pic_flag; /**< IN: This picture is a reference picture */
  int intra_pic_flag; /**< IN: This picture is entirely intra coded */
  unsigned int Reserved[30]; /**< Reserved for future use */

  // IN: Codec-specific data
  union {
    MACVIDMPEG2PICPARAMS mpeg2; /**< Also used for MPEG-1 */
    MACVIDH264PICPARAMS h264;
    MACVIDVC1PICPARAMS vc1;
    MACVIDMPEG4PICPARAMS mpeg4;
    MACVIDJPEGPICPARAMS jpeg;
    MACVIDHEVCPICPARAMS hevc;
    MACVIDVP8PICPARAMS vp8;
    MACVIDVP9PICPARAMS vp9;
    MACVIDAV1PICPARAMS av1;
    unsigned int CodecReserved[1024];
  } CodecSpecific;
} MACVIDPICPARAMS;


/******************************************************/
//! \struct MACVIDPROCPARAMS
//! Picture parameters for postprocessing
//! This structure is used in macvidMapVideoFrame API
/******************************************************/
typedef struct _MACVIDPROCPARAMS {
  int progressive_frame; /**< IN: Input is progressive (deinterlace_mode will be
                            ignored)                */
  int second_field; /**< IN: Output the second field (ignored if deinterlace
                       mode is Weave)         */
  int top_field_first; /**< IN: Input frame is top field first (1st field is
                          top, 2nd field is bottom) */
  int unpaired_field; /**< IN: Input only contains one field (2nd field is
                         invalid)                   */
  // The fields below are used for raw YUV input
  unsigned int reserved_flags; /**< Reserved for future use (set to zero) */
  unsigned int reserved_zero; /**< Reserved (set to zero) */
  unsigned long long
      raw_input_dptr; /**< IN: Input hipDeviceptr_t for raw YUV extensions */
  unsigned int raw_input_pitch; /**< IN: pitch in bytes of raw YUV input (should
                                   be aligned appropriately)      */
  unsigned int
      raw_input_format; /**< IN: Input YUV format (macVideoCodec_enum) */
  unsigned long long
      raw_output_dptr; /**< IN: Output hipDeviceptr_t for raw YUV extensions */
  unsigned int raw_output_pitch; /**< IN: pitch in bytes of raw YUV output
                                    (should be aligned appropriately)     */
  unsigned int Reserved1; /**< Reserved for future use (set to zero) */
  hipStream_t output_stream; /**< IN: stream object used by macvidMapVideoFrame */
  unsigned int Reserved[46]; /**< Reserved for future use (set to zero) */
  unsigned long long*
      histogram_dptr; /**< OUT: Output hipDeviceptr_t for histogram extensions */
  void* Reserved2[1]; /**< Reserved for future use (set to zero) */
} MACVIDPROCPARAMS;


/*********************************************************************************************************/
//! \struct MACVIDGETDECODESTATUS
//! Struct for reporting decode status.
//! This structure is used in macvidGetDecodeStatus API.
/*********************************************************************************************************/
typedef struct _MACVIDGETDECODESTATUS {
  macvidDecodeStatus decodeStatus;
  unsigned int reserved[31];
  void* pReserved[8];
} MACVIDGETDECODESTATUS;

/****************************************************/
//! \struct MACVIDRECONFIGUREDECODERINFO
//! Struct for decoder reset
//! This structure is used in macvidReconfigureDecoder() API
/****************************************************/
typedef struct _MACVIDRECONFIGUREDECODERINFO {
  unsigned int ulWidth; /**< IN: Coded sequence width in pixels, MUST be < =
                           ulMaxWidth defined at MACVIDDECODECREATEINFO  */
  unsigned int ulHeight; /**< IN: Coded sequence height in pixels, MUST be < =
                            ulMaxHeight defined at MACVIDDECODECREATEINFO  */
  unsigned int ulTargetWidth; /**< IN: Post processed output width */
  unsigned int ulTargetHeight; /**< IN: Post Processed output height */
  unsigned int ulNumDecodeSurfaces; /**< IN: Maximum number of internal decode
                                       surfaces */
  unsigned int reserved1[12]; /**< Reserved for future use. Set to Zero */

  /**
   * IN: Area of frame to be displayed. Use-case : Source Cropping
   */
  struct {
    short left;
    short top;
    short right;
    short bottom;
  } display_area;

  /**
   * IN: Target Rectangle in the OutputFrame. Use-case : Aspect ratio Conversion
   */
  struct {
    short left;
    short top;
    short right;
    short bottom;
  } target_rect;

  unsigned int reserved2[11]; /**< Reserved for future use. Set to Zero */
} MACVIDRECONFIGUREDECODERINFO;

/***********************************************************************************************************/
//! VIDEO_DECODER
//!
//! In order to minimize decode latencies, there should be always at least 2
//! pictures in the decode queue at any time, in order to make sure that all
//! decode engines are always busy.
//!
//! Overall data flow:
//!  - macvidGetDecoderCaps(...)
//!  - macvidCreateDecoder(...)
//!  - For each picture:
//!    + macvidDecodePicture(N)
//!    + macvidMapVideoFrame(N-4)
//!    + do some processing in cuda
//!    + macvidUnmapVideoFrame(N-4)
//!    + macvidDecodePicture(N+1)
//!    + macvidMapVideoFrame(N-3)
//!    + ...
//!  - macvidDestroyDecoder(...)
//!
//! NOTE:
//! - When the cuda context is created from a D3D device, the D3D device must
//! also be created
//!   with the D3DCREATE_MULTITHREADED flag.
//! - There is a limit to how many pictures can be mapped simultaneously
//! (ulNumOutputSurfaces)
//! - macvidDecodePicture may block the calling thread if there are too many
//! pictures pending
//!   in the decode queue
/***********************************************************************************************************/

/**********************************************************************************************************************/
//! \fn hipError_t MACAPI macvidGetDecoderCaps(MACVIDDECODECAPS *pdc)
//! Queries decode capabilities of NVDEC-HW based on CodecType, ChromaFormat and
//! BitDepthMinus8 parameters.
//! 1. Application fills IN parameters CodecType, ChromaFormat and
//! BitDepthMinus8 of MACVIDDECODECAPS structure
//! 2. On calling macvidGetDecoderCaps, driver fills OUT parameters if the IN
//! parameters are supported
//!    If IN parameters passed to the driver are not supported by NVDEC-HW, then
//!    all OUT params are set to 0.
//! E.g. on Geforce GTX 960:
//!   App fills - eCodecType = macVideoCodec_H264; eChromaFormat =
//!   macVideoChromaFormat_420; nBitDepthMinus8 = 0; Given IN parameters are
//!   supported, hence driver fills: bIsSupported = 1; nMinWidth   = 48;
//!   nMinHeight  = 16; nMaxWidth = 4096; nMaxHeight = 4096; nMaxMBCount =
//!   65536;
//! CodedWidth*CodedHeight/256 must be less than or equal to nMaxMBCount
/**********************************************************************************************************************/
extern hipError_t MACAPI macvidGetDecoderCaps(MACVIDDECODECAPS* pdc);

/*****************************************************************************************************/
//! \fn hipError_t MACAPI macvidCreateDecoder(MACvideodecoder *phDecoder,
//! MACVIDDECODECREATEINFO *pdci) Create the decoder object based on pdci. A
//! handle to the created decoder is returned
/*****************************************************************************************************/
extern hipError_t MACAPI
macvidCreateDecoder(MACvideodecoder* phDecoder, MACVIDDECODECREATEINFO* pdci);

/*****************************************************************************************************/
//! \fn hipError_t MACAPI macvidDestroyDecoder(MACvideodecoder hDecoder)
//! Destroy the decoder object
/*****************************************************************************************************/
extern hipError_t MACAPI macvidDestroyDecoder(MACvideodecoder hDecoder);

/*****************************************************************************************************/
//! \fn hipError_t MACAPI macvidDecodePicture(MACvideodecoder hDecoder, MACVIDPICPARAMS *pPicParams)
//! Decode a single picture (field or frame)
//! Kicks off HW decoding
/*****************************************************************************************************/
extern hipError_t MACAPI
macvidDecodePicture(MACvideodecoder hDecoder, MACVIDPICPARAMS* pPicParams);

/************************************************************************************************************/
//! \fn hipError_t MACAPI macvidGetDecodeStatus(MACvideodecoder hDecoder, int
//! nPicIdx); Get the decode status for frame corresponding to nPicIdx API is
//! supported for Maxwell and above generation GPUs. API is currently supported
//! for HEVC, H264 and JPEG codecs. API returns hipErrorNotSupported error
//! code for unsupported GPU or codec.
/************************************************************************************************************/
extern hipError_t MACAPI macvidGetDecodeStatus(
    MACvideodecoder hDecoder,
    int nPicIdx,
    MACVIDGETDECODESTATUS* pDecodeStatus);

/*********************************************************************************************************/
//! \fn hipError_t MACAPI macvidReconfigureDecoder(MACvideodecoder hDecoder,
//! MACVIDRECONFIGUREDECODERINFO *pDecReconfigParams) Used to reuse single
//! decoder for multiple clips. Currently supports resolution change, resize
//! params, display area params, target area params change for same codec. Must
//! be called during MACVIDPARSERPARAMS::pfnSequenceCallback
/*********************************************************************************************************/
extern hipError_t MACAPI macvidReconfigureDecoder(
    MACvideodecoder hDecoder,
    MACVIDRECONFIGUREDECODERINFO* pDecReconfigParams);

#if !defined(__MACVID_DEVPTR64) || defined(__MACVID_INTERNAL)
/************************************************************************************************************************/
//! \fn hipError_t MACAPI macvidMapVideoFrame(MACvideodecoder hDecoder, int
//! nPicIdx, unsigned int *pDevPtr,
//!                                         unsigned int *pPitch,
//!                                         MACVIDPROCPARAMS *pVPP);
//! Post-process and map video frame corresponding to nPicIdx for use in cuda.
//! Returns cuda device pointer and associated pitch of the video frame

/************************************************************************************************************************/
extern hipError_t MACAPI macvidMapVideoFrame(
    MACvideodecoder hDecoder,
    int nPicIdx,
    unsigned int* pDevPtr,
    unsigned int* pPitch,
    MACVIDPROCPARAMS* pVPP);

/*****************************************************************************************************/
//! \fn hipError_t MACAPI macvidUnmapVideoFrame(MACvideodecoder hDecoder, unsigned int DevPtr)
//! Unmap a previously mapped video frame
/*****************************************************************************************************/
extern hipError_t MACAPI
macvidUnmapVideoFrame(MACvideodecoder hDecoder, unsigned int DevPtr);
#endif

/****************************************************************************************************************************/
//! \fn hipError_t MACAPI macvidMapVideoFrame64(MACvideodecoder hDecoder, int
//! nPicIdx, unsigned long long *pDevPtr,
//!                                           unsigned int * pPitch,
//!                                           MACVIDPROCPARAMS *pVPP);
//! Post-process and map video frame corresponding to nPicIdx for use in cuda.
//! Returns cuda device pointer and associated pitch of the video frame
/****************************************************************************************************************************/
extern hipError_t MACAPI macvidMapVideoFrame64(
    MACvideodecoder hDecoder,
    int nPicIdx,
    unsigned long long* pDevPtr,
    unsigned int* pPitch,
    MACVIDPROCPARAMS* pVPP);

/**************************************************************************************************/
//! \fn hipError_t MACAPI macvidUnmapVideoFrame64(MACvideodecoder hDecoder,
//! unsigned long long DevPtr); Unmap a previously mapped video frame
/**************************************************************************************************/
extern hipError_t MACAPI
macvidUnmapVideoFrame64(MACvideodecoder hDecoder, unsigned long long DevPtr);

#if defined(__MACVID_DEVPTR64) && !defined(__MACVID_INTERNAL)
#define macvidMapVideoFrame      macvidMapVideoFrame64
#define macvidUnmapVideoFrame    macvidUnmapVideoFrame64
#endif



/********************************************************************************************************************/
//!
//! Context-locking: to facilitate multi-threaded implementations, the following
//! 4 functions provide a simple mutex-style host synchronization. If a non-NULL
//! context is specified in MACVIDDECODECREATEINFO, the codec library will
//! acquire the mutex associated with the given context before making any cuda
//! calls. A multi-threaded application could create a lock associated with a
//! context handle so that multiple threads can safely share the same cuda
//! context:
//!  - use hipCtxPopCurrent immediately after context creation in order to create
//!  a 'floating' context
//!    that can be passed to macvidCtxLockCreate.
//!  - When using a floating context, all cuda calls should only be made within
//!  a macvidCtxLock/macvidCtxUnlock section.
//!
//! NOTE: This is a safer alternative to hipCtxPushCurrent and hipCtxPopCurrent,
//! and is not related to video decoder in any way (implemented as a critical
//! section associated with cuCtx{Push|Pop}Current calls).
/********************************************************************************************************************/

/********************************************************************************************************************/
//! \fn hipError_t MACAPI macvidCtxLockCreate(MACvideoctxlock *pLock, hipCtx_t ctx)
//! This API is used to create CtxLock object
/********************************************************************************************************************/
extern hipError_t MACAPI
macvidCtxLockCreate(MACvideoctxlock* pLock, hipCtx_t ctx);

/********************************************************************************************************************/
//! \fn hipError_t MACAPI macvidCtxLockDestroy(MACvideoctxlock lck)
//! This API is used to free CtxLock object
/********************************************************************************************************************/
extern hipError_t MACAPI macvidCtxLockDestroy(MACvideoctxlock lck);

/********************************************************************************************************************/
//! \fn hipError_t MACAPI macvidCtxLock(MACvideoctxlock lck, unsigned int
//! reserved_flags) This API is used to acquire ctxlock
/********************************************************************************************************************/
extern hipError_t MACAPI
macvidCtxLock(MACvideoctxlock lck, unsigned int reserved_flags);

/********************************************************************************************************************/
//! \fn hipError_t MACAPI macvidCtxUnlock(MACvideoctxlock lck, unsigned int
//! reserved_flags) This API is used to release ctxlock
/********************************************************************************************************************/
extern hipError_t MACAPI
macvidCtxUnlock(MACvideoctxlock lck, unsigned int reserved_flags);

/**********************************************************************************************/

#if defined(__cplusplus)
}

// Auto-lock helper for C++ applications
class CCtxAutoLock {
 private:
  MACvideoctxlock m_ctx;

 public:
  CCtxAutoLock(MACvideoctxlock ctx) : m_ctx(ctx) {
    macvidCtxLock(m_ctx, 0);
  }

  ~CCtxAutoLock() {
    macvidCtxUnlock(m_ctx, 0);
  }
};

#endif /* __cplusplus */

#endif // __MAC_VIDEO_H__
