/* FlashVM: version availability of additional ActionScript gradient modes. */
#ifndef FVM_STANDARD_GRADIENT_CONSTANTS_H
#define FVM_STANDARD_GRADIENT_CONSTANTS_H                     /* Guard the MovieClip gradient version policy. */
#define FVM_MOVIECLIP_GRADIENT_SPREAD_MIN_VERSION 8U          /* Nonpad spread parameters appeared in Flash8. */
#define FVM_MOVIECLIP_LINE_GRADIENT_VERSION_ATTRIBUTE 0x1000U /* Hide lineGradientStyle before SWF8. */
#define FVM_MOVIECLIP_GRADIENT_INTERPOLATION_MIN_VERSION 8U   /* linearRGB became available in Flash8. */
#define FVM_MOVIECLIP_GRADIENT_FOCAL_MIN_VERSION 8U           /* Noncenter radial focal positions require Flash8. */
#define FVM_MOVIECLIP_GRADIENT_RADIUS 819.2                    /* Half the SWF gradient coordinate span in pixels. */
#define FVM_MOVIECLIP_GRADIENT_DIAMETER 1638.4                 /* Full span used by the script gradient box. */
#define FVM_MOVIECLIP_GRADIENT_MIN_DETERMINANT 1e-20           /* Smallest usable determinant after normalization. */
#define FVM_MOVIECLIP_GRADIENT_MAX_RATIO 255U                  /* Largest encoded color-stop position. */
#endif
