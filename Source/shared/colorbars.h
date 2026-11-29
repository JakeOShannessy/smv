
#ifndef COLORBARS_H_DEFINED
#define COLORBARS_H_DEFINED

#include "options_common.h"
#include "datadefs.h"
#if defined(_WIN32)
#include <windows.h>
#endif
#include GLU_H
#include GL_H
#define FILE_UPDATE 6

#define CB_RAINBOW 0
#define CB_ORIGINAL 1
#define CB_LINEAR 2
#define CB_DIVERGENT 3
#define CB_CIRCULAR 4
#define CB_DEPRECATED 5
#define CB_USER 6
#define CB_OTHER 7
#define INTERP_RGB 0
#define INTERP_LAB 1

// Declares a number of readonly color defaults.
extern CCC float mat_ambient_orig[4];
extern CCC float mat_specular_orig[4];
extern CCC float ventcolor_orig[4];
extern CCC float block_ambient_orig[4];
extern CCC float block_specular_orig[4];

/* --------------------------  colordata ------------------------------------ */

typedef struct _colordata {
  float color[4], full_color[4], bw_color[4];
  struct _colordata *nextcolor;
} colordata;

typedef struct _colorbardata {
  /// @brief The label used in GUI menus
  char menu_label[1024];
  /// @brief The category of colorbar: rainbow, linear, divergent, etc.
  char colorbar_type[256];
  int nnodes, nnodes_orig, node_index_orig[1024], nodehilight, type;
  unsigned char node_rgb_orig[3 * 1024], node_rgb[3 * 1024],
      colorbar_alpha[1024];
  unsigned char node_index[1024]; // colorbar index
  float node_dist[1024];
  float colorbar_dist[256];
  int dist_ind[256];
  float colorbar_dist_delta[1024];
  /// @brief Is the interpolation RGB (INTERP_RGB) or LAB (INTERP_LAB)?
  int interp;
  int can_adjust, adjusted;
  float colorbar_rgb[3 * 1024], colorbar_lab[3 * 1024];
} colorbardata;

#define MAX_TOP_LABEL_LENGTH 256
typedef struct _top_labels {
  /// @brief The type of value this data is, e.g.: slice, plot3d
  char value_category[MAX_TOP_LABEL_LENGTH];
  /// @brief Some categories have subcategories, e.g., HVAC has node and duct.
  /// This is optional as it does not apply in all cases. Just leave as an empty
  /// string when not in use.
  char subcategory[MAX_TOP_LABEL_LENGTH];
  /// @brief The quantity being shown, e.g., temp, VIS_C
  char quantity[MAX_TOP_LABEL_LENGTH];
  /// @brief The units of the quantity, e.g., C, K, m/s
  char units[MAX_TOP_LABEL_LENGTH];
  /// @brief Optionally, a scale factor, e.g., ×10⁻³
  char scale_factor[MAX_TOP_LABEL_LENGTH];
} top_labels;

typedef struct _scalebarticks {
  /// @brief An allocated array of floats that correspond to the tick values
  /// from the start of the scale bar to the end of the scale bar. Note that
  /// this is not necessarily low to high but may also be high to low. The range
  /// is from ticks[0] to ticks[n_ticks-1].
  float *ticks;
  /// @brief The first and last ticks do not have to be at the ends of the
  /// scale. Each end of the scale is specified by start_value and end_value.
  float start_value;
  /// @brief The first and last ticks do not have to be at the ends of the
  /// scale. Each end of the scale is specified by start_value and end_value.
  float end_value;
  /// @brief The labels for each of the tick values.
  char **tick_labels;
  /// @brief The number of ticks and the length of the ticks arrays. If zero,
  /// this structure has not been initialized, otherwise the value must be at
  /// least 2.
  int n_ticks;
} scalebarticks;


typedef struct _scalebar_legend {
  /// @brief Labels that appear at the top or end of the scale bar to describe
  /// the scale bar.
  top_labels labels;
  /// @brief Ticks that will bar marked (with labels) on the scale bar.
  scalebarticks ticks;
} scalebar_legend;

typedef struct _scalebar {
  /// @brief A scalebar can have one or more "legends", i.e., the numerical and
  /// text parts that refer to the colorbar. It's technically possible to have
  /// no legends associated in a scalebar and just have the colorbar, but that
  /// would be unusual and wouldn't serve much puspose.
  scalebar_legend *legends;
  /// @brief The number of legends, the length of the legends field.
  int n_legends;
  /// @brief The color scheme that will be used for the scale bar.
  colorbardata *colorbar;
  char *units;
  /// @brief A single contour value has been set and the value in selected_value
  /// is valid. This is set at this top level as each legend shares a single
  /// colorbar, therefore we can only set one value.
  int has_selected;
  /// @brief The selected single contour value. This value is only guaranteed to
  /// be valid if has_selected is true. As all legends must share a single
  /// value, this is just a value in the range [0,1].
  float selected_value;
  int selection_width;
  /// @brief A power-law transform is applied
  int has_power_law;
  /// @brief The value of the power law transform in the range (0,∞)
  float power_law_value;
} scalebar;

typedef struct _scalebar_def {
  // TODO: some states are incompatible
  scalebar_legend *slcf_legend;
  scalebar_legend *bndf_legend;
  /// @brief The color scheme that will be used for the scale bar (future use).
  colorbardata *colorbar;
} scalebar_def;

typedef struct {
  /// @brief The capacity of the colorbarinfo array.
  int capacity;
  /// @brief The number of colorbars in the collection
  int ncolorbars;
  /// @brief An array of colorbars of length ncolorbars
  colorbardata *colorbarinfo;
  /// @brief How many of the colobars in colorbarinfo are defaults?
  int ndefaultcolorbars;

  int bw_colorbar_index;
  int fire_colorbar_index;
  colorbardata *fire_colorbar;

  colorbardata *levelset_colorbar;

  int split_colorbar_index;
  colorbardata *split_colorbar;
  int co2_colorbar_index;
  int iso_colorbar_index;
} colorbar_collection;

typedef struct {
  int contour_type;
  // bool
  int use_transparency_data;
  float transparent_level;
  // bool
  int colorbar_flip;
  int colorbar_linewidth;
  int colorbar_index;
  float colorbar_shift;
  int colorbar_selection_width;
  int setbw;
  int show_extreme_mindata;
  int show_extreme_maxdata;
  unsigned char rgb_below_min[3];
  unsigned char rgb_above_max[3];
} color_options;

/**
 * @brief Get a colorbar given a label.
 *
 * @param[in] colorbars The colorbar collection to search through.
 * @param[in] label The label of the colorbar.
 * @return A pointer to the colorbar, or NULL if no matching colorbar was found.
 */
EXTERNCPP colorbardata *GetColorbar(colorbar_collection *colorbars,
                                    const char *label);

/**
 * @brief Append a new (blank) colorbar to the colorbar collection.
 *
 * @param[inout] colorbars The colorbar collection.
 * @return A pointer to the new colorbar.
 */
EXTERNCPP colorbardata *NewColorbar(colorbar_collection *colorbars);
/**
 * @brief Read a colorbar from a CSV file into a colorbar struct.
 *
 * @param[out] colorbar The colorbar to read the data into.
 * @param[in] filepath The filepath of the CSV file.
 * @param[in] colorbar_type The type of the colorbar (string label).
 * @param[in] type The type of the colorbar (enum).
 * @return 0 on success, non-zero on failure.
 */
EXTERNCPP int ReadCSVColorbar(colorbardata *colorbar, const char *filepath,
                              const char *colorbar_type, int type);
/**
 * @brief Initialize the default colorbars. This includes:
 *    - Initializing the colorbars which are hardcoded.
 *    - Reading and initializing from the SMV_ROOT_DIR.
 *    - Reading and initializing from the use config directory.
 *
 * @param colorbars The colorbar collection to read into.
 * @param show_extreme_mindata Should this colorbar color data below it's
 * bounds?
 * @param rgb_below_min What color should data below the minimum bound be
 * colored.
 * @param show_extreme_maxdata Should this colorbar color data above it's
 * bounds?
 * @param rgb_above_max What color should data above the maximum bound be
 * colored.
 * @param colorbarcopyinfo
 */
EXTERNCPP void InitDefaultColorbars(colorbar_collection *colorbars,
                                    int show_extreme_mindata,
                                    unsigned char rgb_below_min[3],
                                    int show_extreme_maxdata,
                                    unsigned char rgb_above_max[3],
                                    colorbardata **colorbarcopyinfoptr);

EXTERNCPP void AdjustColorBar(colorbardata *cbi);
EXTERNCPP void RemapColorbar(colorbardata *cbi, int show_extreme_mindata,
                             unsigned char rgb_below_min[3],
                             int show_extreme_maxdata,
                             unsigned char rgb_above_max[3]);
EXTERNCPP void Lab2XYZ(float *xyz, float *lab);
EXTERNCPP void CheckLab(void);
EXTERNCPP void FRgb2Lab(float *rgb_arg, float *lab);
EXTERNCPP void GetColorDist(colorbardata *cbi, int option, float *min,
                            float *max);
EXTERNCPP int MakeUniformScalebarTicks(scalebarticks *sbt, float start,
                                       float end, int n_ticks, int ndecimals,
                                       int fixed_point, float colorbar_shift_value);
EXTERNCPP int MakeNonUniformScalebarTicks(scalebarticks *sbt,
                                          float *tick_values, int n_ticks,
                                          float start, float end, int ndecimals,
                                          int fixed_point);
EXTERNCPP scalebar_legend *NewScalebarLegend();
EXTERNCPP void ClearScalebarLegend(scalebar_legend *sbl);
EXTERNCPP void CopyScalebarLegend(scalebar_legend *dst,
                                  const scalebar_legend *src);
EXTERNCPP void CreateColorTable(const colorbardata *cbi,
                                const color_options *options,
                                float rgba[MAXRGB][4]);
#endif
