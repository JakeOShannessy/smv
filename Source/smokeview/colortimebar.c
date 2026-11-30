#include "dmalloc.h"
#include "options.h"
#include "shared_structures.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>

#include GLUT_H

#include "smokeviewvars.h"
#include "glui_bounds.h"
#include "string_util.h"
#include "IOscript.h"
#include "viewports.h"

#include "colorbars.h"

/* ------------------ UpdateTimeLabels ------------------------ */

void UpdateTimeLabels(void){
  float time0;

  time0 = timeoffset+GetTime();
  if(current_script_command!=NULL&&IS_LOADRENDER){
    time0 = current_script_command->fval4;
  }

  if(vishmsTimelabel==1){
    int hour, min, sec, sec10;
    char sign[2];

    if(time0<0){
      strcpy(sign, "-");
      time0 = ABS(time0);
    }
    else{
      strcpy(sign, " ");
    }
    hour = time0/3600;
    min = (int)(time0/60.0-60.0*hour);
    sec10 = (int)(10*(time0-60.0*min-3600.0*hour));
    sec = sec10/10;
    sec10 = sec10-10*sec;
    sprintf(timelabel, "  %s%i:%.2i:%.2i.%i", sign, hour, min, sec, sec10);
  }
  else{
    float dt;
    char timeval[30], *timevalptr;

    if(current_script_command!=NULL&&IS_LOADRENDER){
      dt = current_script_command->fval5;
    }
    else{
      if(global_times!=NULL && nglobal_times>1){
        dt = global_times[1]-global_times[0];
      }
      else{
        dt = 0.0;
      }
    }
    if(dt<0.0)dt = -dt;
    timevalptr = Time2TimeLabel(time0, dt, timeval, force_fixedpoint);
    strcpy(timelabel, "");
    if(visFrameTimelabel==1)strcat(timelabel, "Time: ");
    strcat(timelabel, timevalptr);
  }

  {
    int itime_val;

    if(current_script_command!=NULL&&IS_LOADRENDER){
      itime_val = script_itime;
    }
    else{
      itime_val = iglobal_times;
    }

    if(visFrameTimelabel==1){
      sprintf(framelabel, "Frame: %i", itime_val);
    }
    else{
      sprintf(framelabel, "%i", itime_val);
    }
  }

  if(global_scase.hrrptr!=NULL&&global_times!=NULL&&vis_hrr_label==1){
    float hrr;
    int itime;

    itime = GetInterval(GetTime(), global_scase.timeptr->vals, global_scase.timeptr->nvals);
    hrr = global_scase.hrrptr->vals[itime];
    if(hrr<1.0){
      sprintf(hrrlabel,"HRR: %4.1f W",hrr*1000.0);
    }
    else if(hrr>1000.0){
      sprintf(hrrlabel,"HRR: %4.1f MW",hrr/1000.0);
    }
    else{
      sprintf(hrrlabel,"HRR: %4.1f kW",hrr);
    }
  }
  else{
    strcpy(hrrlabel, "");
  }
}

/* ------------------ DrawTimebar ------------------------ */

void DrawTimebar(float xleft, float xright, float ybot, float ytop){
  float xxright;

  if(xright<=xleft)return;
  DISABLE_LIGHTING;

  glLineWidth(global_scase.linewidth);
  glBegin(GL_LINE_LOOP);
  glColor4fv(timebarcolor);
  glVertex2f(xleft,ybot);
  glVertex2f(xright,ybot);
  glVertex2f(xright,ytop);
  glVertex2f(xleft,ytop);
  glEnd();

  xxright = xright;
  if(current_script_command!=NULL&&IS_LOADRENDER){
    float factor, time_min, time_max, time_now;

    time_min = current_script_command->fval2;
    time_max = current_script_command->fval3;
    if(time_max>time_min){
      time_now = current_script_command->fval4;
      factor = CLAMP((time_now-time_min)/(time_max-time_min), 0.0, 1.0);
      xxright = (1.0-factor)*xleft+factor*xright;
    }
  }
  else{
// draw time bar proportional to time
    float factor=0.0, dtime=0.0;

    if(nglobal_times>1){
      dtime = global_times[nglobal_times-1] - global_times[0];
    }
    if(dtime!=0.0&&nglobal_times>1){
      factor = CLAMP((GetTime() - global_times[0])/dtime, 0.0, 1.0);
    }
    xxright = xleft*(1.0-factor) + xright*factor;
  }
  glBegin(GL_POLYGON);
  glColor4fv(timebarcolor);
  glVertex2f(xleft,ybot);
  glVertex2f(xxright,ybot);
  glVertex2f(xxright,ytop);
  glVertex2f(xleft,ytop);
  glEnd();
}

/* ------------------ DrawColorbarPathRGB ------------------------ */

void DrawColorbarPathRGB(void){
  int i;
  colorbardata *cbi;
  int ncolors;

  if(show_firecolormap==0){
    cbi = colorbars.colorbarinfo + colorbartype;
  }
  else{
    cbi = colorbars.colorbarinfo+colorbars.fire_colorbar_index;
  }
  glPointSize(5.0);
  glBegin(GL_POINTS);
  for(i=0; i<255; i++){
    float *rgbi;

    rgbi=cbi->colorbar_rgb+3*i;
    glColor3fv(rgbi);
    glVertex3fv(rgbi);
  }
  glEnd();

  glPointSize(10.0);
  glBegin(GL_POINTS);
  for(i=0; i<cbi->nnodes; i++){
    unsigned char *rrgb;

    rrgb=cbi->node_rgb+3*i;
    glColor3ubv(rrgb);
    glVertex3f(rrgb[0]/255.0,rrgb[1]/255.0,rrgb[2]/255.0);
  }
#define PLEFT2 -0.1
#define PRIGHT2 1.1

  glEnd();

  // draw rgb color axes

  glLineWidth(5.0);
  glBegin(GL_LINES);
  glColor3f(1.0,0.0,0.0);
  glVertex3f( PLEFT2,PLEFT2,PLEFT2);
  glVertex3f(PRIGHT2,PLEFT2,PLEFT2);

  glColor3f(0.0,1.0,0.0);
  glVertex3f(PLEFT2, PLEFT2,PLEFT2);
  glVertex3f(PLEFT2,PRIGHT2,PLEFT2);

  glColor3f(0.0,0.0,1.0);
  glVertex3f(PLEFT2,PLEFT2, PLEFT2);
  glVertex3f(PLEFT2,PLEFT2,PRIGHT2);

  glEnd();
  Output3Text(foregroundcolor, PRIGHT2, PLEFT2,  PLEFT2,  "R");
  Output3Text(foregroundcolor, PLEFT2,  PRIGHT2, PLEFT2,  "G");
  Output3Text(foregroundcolor, PLEFT2,  PLEFT2,  PRIGHT2, "B");

  if(colorbarpoint>=0&&colorbarpoint<cbi->nnodes){
    unsigned char *rgbleft;

    rgbleft = cbi->node_rgb+3*colorbarpoint;

    glPointSize(20.0);
    glBegin(GL_POINTS);
    glColor3ubv(rgbleft);
    glVertex3f(rgbleft[0]/255.0,rgbleft[1]/255.0,rgbleft[2]/255.0);
    glEnd();
  }

  {
    float xdenorm, ydenorm, zdenorm;

    glPointSize(10.0);
    glBegin(GL_POINTS);
    for(i=0; i<cbi->nnodes; i++){
      float *rgbi;
      float dzpoint;

      rgbi = cbi->colorbar_rgb+3*cbi->node_index[i];
      dzpoint = (float)cbi->node_index[i]/255.0;
      glColor3fv(rgbi);
      glVertex3f(1.5,0.0,dzpoint);
    }
    glEnd();

    xdenorm = SMV2FDS_X(1.55);
    ydenorm = SMV2FDS_Y(0.0);
    if(fontindex==SCALED_FONT)ScaleFont3D();
    glPushMatrix();
    glScalef(SCALE2SMV(1.0),SCALE2SMV(1.0),SCALE2SMV(1.0));
    glTranslatef(-global_scase.xbar0,-global_scase.ybar0,-global_scase.zbar0);
    int skip = 1;
    if(cbi->nnodes > 16)skip = cbi->nnodes / 16;
    for(i=0; i<cbi->nnodes; i+=skip){
      char cbuff[1024];
      float dzpoint;

      dzpoint = (float)cbi->node_index[i]/255.0;
      zdenorm = SMV2FDS_Z(dzpoint);
      sprintf(cbuff,"%i",(int)cbi->node_index[i]);
      Output3Text(foregroundcolor, xdenorm,ydenorm,zdenorm, cbuff);
    }
    glPopMatrix();
    glLineWidth(5.0);
    if(colorbarpoint>=0&&colorbarpoint<cbi->nnodes){
      float *rgbi;
      float dzpoint;

      glPointSize(20.0);
      glBegin(GL_POINTS);
      rgbi = cbi->colorbar_rgb+3*cbi->node_index[colorbarpoint];
      dzpoint = (float)cbi->node_index[colorbarpoint]/255.0;
      glColor3fv(rgbi);
      glVertex3f(1.5,0.0,dzpoint);
      glEnd();
    }
    if(show_firecolormap!=0){
      char vvlabel[255];
      float vval_min, vval_cutoff, vval_max;

      if(have_fire==HRRPUV_index&&smoke_render_option==RENDER_SLICE){
        vval_min=global_scase.hrrpuv_min;
        vval_cutoff=global_hrrpuv_cb_min;
        vval_max=global_scase.hrrpuv_max;
      }
      else{
        vval_min=global_scase.temp_min;
        vval_cutoff= global_temp_cb_min;
        vval_max= global_temp_cb_max;
      }
      sprintf(vvlabel,"%4.0f",vval_min);
      Output3Text(foregroundcolor, 1.0,0.0,0.0,vvlabel);

      sprintf(vvlabel,"%4.0f",vval_cutoff);
      Output3Text(foregroundcolor, 1.0,0.0,(vval_cutoff-vval_min)/(vval_max-vval_min),vvlabel);

      sprintf(vvlabel,"%4.0f",vval_max);
      Output3Text(foregroundcolor, 1.0,0.0,1.0,vvlabel);
    }

    if(show_firecolormap!=0){
      ncolors=MAXSMOKERGB-1;
    }
    else{
      ncolors=MAXRGB-1;
    }
    glBegin(GL_TRIANGLES);
    for(i=1; i<ncolors; i++){
      float *rgbi;
      float zbot, ztop;
      float black[3] = {0.0, 0.0, 0.0};

      rgbi = cbi->colorbar_rgb + 3 * i;
      if(show_Lab_dist_bars == 1 && ncolors == 255 && cbi->dist_ind[i] == 1){
        rgbi = black;
      }
      glColor3fv(rgbi);
      zbot=(float)i/(float)ncolors;
      ztop=(float)(i+1)/(float)ncolors;

      glVertex3f(1.1,0.0,zbot);
      glVertex3f(1.3,0.0,zbot);
      glVertex3f(1.3,0.0,ztop);

      glVertex3f(1.1,0.0,zbot);
      glVertex3f(1.3,0.0,ztop);
      glVertex3f(1.3,0.0,zbot);

      glVertex3f(1.1,0.0,zbot);
      glVertex3f(1.3,0.0,ztop);
      glVertex3f(1.1,0.0,ztop);

      glVertex3f(1.1,0.0,zbot);
      glVertex3f(1.1,0.0,ztop);
      glVertex3f(1.3,0.0,ztop);

      glVertex3f(1.2,-0.1,zbot);
      glVertex3f(1.2, 0.1,zbot);
      glVertex3f(1.2, 0.1,ztop);

      glVertex3f(1.2,-0.1,zbot);
      glVertex3f(1.2, 0.1,ztop);
      glVertex3f(1.2, 0.1,zbot);

      glVertex3f(1.2,-0.1,zbot);
      glVertex3f(1.2, 0.1,ztop);
      glVertex3f(1.2,-0.1,ztop);

      glVertex3f(1.2,-0.1,zbot);
      glVertex3f(1.2,-0.1,ztop);
      glVertex3f(1.2, 0.1,ztop);
    }
    glEnd();
  }
}

/* ------------------ DrawColorbarPathCIELab ------------------------ */

void DrawColorbarPathCIELab(void){
  int i;
  colorbardata *cbi;

  if(show_firecolormap == 0){
    cbi = colorbars.colorbarinfo + colorbartype;
  }
  else{
    cbi = colorbars.colorbarinfo + colorbars.fire_colorbar_index;
  }
  glPointSize(5.0);
  glBegin(GL_POINTS);
  for(i = 0; i < 255; i++){
    float *rgbi, xyz[3];

    rgbi = cbi->colorbar_rgb + 3 * i;
    glColor3fv(rgbi);
    Lab2XYZ(xyz, cbi->colorbar_lab + 3*i);
    glVertex3f(xyz[1], xyz[2], xyz[0]);
  }
  glEnd();

#ifdef _DEBUG
  for(i = 7; i < 255; i += 8){
    float xyz1[3], xyz2[3];
    char label[32];

    sprintf(label, "%.2f", cbi->colorbar_dist[i]-cbi->colorbar_dist[i-7]);
    Lab2XYZ(xyz2, cbi->colorbar_lab + 3 * i);
    Lab2XYZ(xyz1, cbi->colorbar_lab + 3 * (i + 1 - 8));
    xyz1[0] = (xyz1[0] + xyz2[0]) / 2.0;
    xyz1[1] = (xyz1[1] + xyz2[1]) / 2.0;
    xyz1[2] = (xyz1[2] + xyz2[2]) / 2.0;
    Output3Text(foregroundcolor, xyz1[1], xyz1[2], xyz1[0], label);
  }
#endif

  glPointSize(10.0);
  glBegin(GL_POINTS);
  for(i = 0; i < 256; i+=8){
    float *rgbi, xyz[3];

    rgbi = cbi->colorbar_rgb + 3 * i;
    glColor3fv(rgbi);
    Lab2XYZ(xyz, cbi->colorbar_lab + 3*i);
    glVertex3f(xyz[1],xyz[2],xyz[0]);
  }
  glEnd();

  glColor3fv(foregroundcolor);
  glLineWidth(5.0);
  glBegin(GL_LINES);
  glVertex3f(PLEFT2, PLEFT2, PLEFT2);
  glVertex3f(PRIGHT2, PLEFT2, PLEFT2);

  glVertex3f(PLEFT2, PLEFT2, PLEFT2);
  glVertex3f(PLEFT2, PRIGHT2, PLEFT2);

  glVertex3f(PLEFT2, PLEFT2, PLEFT2);
  glVertex3f(PLEFT2, PLEFT2, PRIGHT2);
  glEnd();
  Output3Text(foregroundcolor, PRIGHT2, PLEFT2,  PLEFT2,  "a*");
  Output3Text(foregroundcolor, PLEFT2,  PRIGHT2, PLEFT2,  "b*");
  Output3Text(foregroundcolor, PLEFT2,  PLEFT2,  PRIGHT2, "L*");

  glPointSize(10.0);
  glBegin(GL_POINTS);
  for(i = 0; i < cbi->nnodes; i++){
    float *rgbi;
    float dzpoint;

    rgbi = cbi->colorbar_rgb + 3 * cbi->node_index[i];
    dzpoint = (float)cbi->node_index[i] / 255.0;
    glColor3fv(rgbi);
    glVertex3f(1.5, 0.0, dzpoint);
  }
  glEnd();

  float xdenorm, ydenorm, zdenorm;
  xdenorm = SMV2FDS_X(1.55);
  ydenorm = SMV2FDS_Y(0.0);
  if(fontindex == SCALED_FONT)ScaleFont3D();
  glPushMatrix();
  glScalef(SCALE2SMV(1.0), SCALE2SMV(1.0), SCALE2SMV(1.0));
  glTranslatef(-global_scase.xbar0, -global_scase.ybar0, -global_scase.zbar0);
  int skip = 1;
  if(cbi->nnodes > 16)skip = cbi->nnodes / 16;
  for(i = 0; i < cbi->nnodes; i+=skip){
    char cbuff[1024];
    float dzpoint;

    dzpoint = (float)cbi->node_index[i] / 255.0;
    zdenorm = SMV2FDS_Z(dzpoint);
    sprintf(cbuff, "%i", (int)cbi->node_index[i]);
    Output3Text(foregroundcolor, xdenorm, ydenorm, zdenorm, cbuff);
  }
  glPopMatrix();

  int ncolors;
  if(show_firecolormap!=0){
    ncolors=MAXSMOKERGB-1;
  }
  else{
    ncolors=MAXRGB-1;
  }
  glBegin(GL_TRIANGLES);
  for(i=1; i<ncolors; i++){
    float *rgbi;
    float zbot, ztop;
    float black[3] = {0.0,0.0,0.0};

    rgbi = cbi->colorbar_rgb + 3 * i;
    if(show_Lab_dist_bars==1&&ncolors == 255&&cbi->dist_ind[i]==1){
      rgbi = black;
    }
    glColor3fv(rgbi);
    zbot=(float)i/(float)ncolors;
    ztop=(float)(i+1)/(float)ncolors;

    glVertex3f(1.1,0.0,zbot);
    glVertex3f(1.3,0.0,zbot);
    glVertex3f(1.3,0.0,ztop);

    glVertex3f(1.1,0.0,zbot);
    glVertex3f(1.3,0.0,ztop);
    glVertex3f(1.3,0.0,zbot);

    glVertex3f(1.1,0.0,zbot);
    glVertex3f(1.3,0.0,ztop);
    glVertex3f(1.1,0.0,ztop);

    glVertex3f(1.1,0.0,zbot);
    glVertex3f(1.1,0.0,ztop);
    glVertex3f(1.3,0.0,ztop);

    glVertex3f(1.2,-0.1,zbot);
    glVertex3f(1.2, 0.1,zbot);
    glVertex3f(1.2, 0.1,ztop);

    glVertex3f(1.2,-0.1,zbot);
    glVertex3f(1.2, 0.1,ztop);
    glVertex3f(1.2, 0.1,zbot);

    glVertex3f(1.2,-0.1,zbot);
    glVertex3f(1.2, 0.1,ztop);
    glVertex3f(1.2,-0.1,ztop);

    glVertex3f(1.2,-0.1,zbot);
    glVertex3f(1.2,-0.1,ztop);
    glVertex3f(1.2, 0.1,ztop);
  }
  glEnd();
}
/* ------------------ UpdateCurrentColorbar ------------------------ */

void UpdateCurrentColorbar(colorbardata *cb){
  current_colorbar = cb;
}

/* ------------------ UpdateColorbarOrig ------------------------ */

void UpdateColorbarOrig(void){
  int i;

  for(i = 0; i < colorbars.ncolorbars; i++){
    colorbardata *cbi;

    cbi = colorbars.colorbarinfo + i;
    cbi->nnodes_orig = cbi->nnodes;
    memcpy(cbi->node_index_orig, cbi->node_index, cbi->nnodes*sizeof(int));
    memcpy(cbi->node_rgb_orig,   cbi->node_rgb,   cbi->nnodes*sizeof(int));
  }
}

/* ------------------ RevertColorbar ------------------------ */

void RevertColorBar(colorbardata *cbi){
  cbi->nnodes = cbi->nnodes_orig;
  memcpy(cbi->node_index, cbi->node_index_orig, cbi->nnodes*sizeof(int));
  memcpy(cbi->node_rgb,   cbi->node_rgb_orig,   cbi->nnodes*sizeof(int));
}

/* ------------------ CompareColorbars ------------------------ */

int CompareColorbars(const void *arg1, const void *arg2){
  colorbardata *cbi, *cbj;
  int *i, *j;

  i = (int *)arg1;
  j = (int *)arg2;
  cbi = colorbars.colorbarinfo + *i;
  cbj = colorbars.colorbarinfo + *j;
  if(cbi->type<cbj->type)return -1;
  if(cbi->type>cbj->type)return 1;
  return STRCMP(cbi->menu_label, cbj->menu_label);
}

/* ------------------ SortColorBars ------------------------ */

void SortColorBars(void){
  int i;
  char label_bound[255], label_edit[255];
  char toggle_label1[255], toggle_label2[255];

  strcpy(toggle_label1, "");
  if(index_colorbar1 >= 0){
    colorbardata *cbt1;
    cbt1 = colorbars.colorbarinfo + index_colorbar1;
    strcpy(toggle_label1,cbt1->menu_label);
  }
  strcpy(toggle_label2, "");
  if(index_colorbar2 >= 0){
    colorbardata *cbt2;

    cbt2 = colorbars.colorbarinfo + index_colorbar2;
    strcpy(toggle_label2, cbt2->menu_label);
  }
  strcpy(label_edit, "");
  if(colorbartype >= 0){
    colorbardata *cbt1;
    cbt1 = colorbars.colorbarinfo + colorbartype;
    strcpy(label_edit, cbt1->menu_label);
  }
  strcpy(label_bound, "");
  if(colorbartype >= 0){
    colorbardata *cbt1;
    cbt1 = colorbars.colorbarinfo + colorbartype;
    strcpy(label_bound, cbt1->menu_label);
  }

  FREEMEMORY(colorbar_list_sorted);
  NewMemory((void **)&colorbar_list_sorted, colorbars.ncolorbars*sizeof(int));
  FREEMEMORY(colorbar_list_inverse);
  NewMemory((void **)&colorbar_list_inverse, colorbars.ncolorbars*sizeof(int));
  for(i=0; i<colorbars.ncolorbars; i++){
    colorbardata *cbi;

    cbi = colorbars.colorbarinfo + i;
    cbi->type = CB_OTHER;
    if(strcmp(cbi->colorbar_type, "rainbow")==0)cbi->type      = CB_RAINBOW;
    if(strcmp(cbi->colorbar_type, "linear")==0)cbi->type       = CB_LINEAR;
    if(strcmp(cbi->colorbar_type, "divergent")==0)cbi->type    = CB_DIVERGENT;
    if(strcmp(cbi->colorbar_type, "circular")==0)cbi->type     = CB_CIRCULAR;
    if(strcmp(cbi->colorbar_type, "deprecated")==0)cbi->type   = CB_DEPRECATED;
    if(strcmp(cbi->colorbar_type, "original") == 0)cbi->type   = CB_ORIGINAL;
    if(strcmp(cbi->colorbar_type, "user defined")==0)cbi->type = CB_USER;
    colorbar_list_sorted[i] = i;
  }
  qsort((colorbardata *)colorbar_list_sorted, (size_t)colorbars.ncolorbars, sizeof(int), CompareColorbars);
  for(i=0; i<colorbars.ncolorbars; i++){
    colorbar_list_inverse[colorbar_list_sorted[i]] = i;
  }

  colorbardata *cb;

  colorbars.bw_colorbar_index = -1;
  cb = GetColorbar(&colorbars, "black->white");
  if(cb != NULL)colorbars.bw_colorbar_index = cb - colorbars.colorbarinfo;

  // TODO: what if there is no "fire" colorbar
  cb = GetColorbar(&colorbars, "fire");
  colorbars.fire_colorbar_index=cb-colorbars.colorbarinfo;
  fire_colorbar=cb;

  cb = GetColorbar(&colorbars, "fire line (level set)");
  levelset_colorbar=cb-colorbars.colorbarinfo;

  colorbars.split_colorbar_index = -1;
  cb = GetColorbar(&colorbars, "split");
  split_colorbar=cb;
  if(cb != NULL)colorbars.split_colorbar_index = cb - colorbars.colorbarinfo;

  cb = GetColorbar(&colorbars, "CO2");
  colorbars.co2_colorbar_index = cb - colorbars.colorbarinfo;

  colorbartype       = colorbartype_default;
  colorbars.iso_colorbar_index = colorbartype_default;
  cb = NULL;
  if(strlen(toggle_label1)>0)cb = GetColorbar(&colorbars, toggle_label1);
  if(cb!=NULL)index_colorbar1 = cb - colorbars.colorbarinfo;

  cb = NULL;
  if(strlen(toggle_label2) > 0)cb = GetColorbar(&colorbars, toggle_label2);
  if(cb != NULL)index_colorbar2 = cb - colorbars.colorbarinfo;
  cb = NULL;
  if(strlen(label_edit) > 0)cb = GetColorbar(&colorbars, label_edit);
  if(cb != NULL)colorbartype = cb - colorbars.colorbarinfo;

  cb = NULL;
  if(strlen(label_bound) > 0)cb = GetColorbar(&colorbars, label_bound);
  if(cb != NULL)colorbartype= cb - colorbars.colorbarinfo;
}

/* ------------------ UpdateColorbarDialogs ------------------------ */

void UpdateColorbarDialogs(void){
  SortColorBars();
  GLUIUpdateColorbarListEdit(1, CB_DELETE);
  GLUIUpdateColorbarListBound(1);
  GLUIUpdateColorbarListEdit(2, CB_DELETE);
  GLUIUpdateColorbarListEdit(3, CB_DELETE);
  GLUIUpdateColorbarListBound(2);
  GLUIUpdateColorbarListBound(3);
  GLUIUpdateColorbarBound();
  GLUIUpdateColorbarEdit();
  GLUIColorbarCB(COLORBAR_LIST);
}

/* ------------------ AddColorbar ------------------------ */

int AddColorbar(int icolorbar){
  char cb_label[255];

  colorbardata *cb_from = colorbars.colorbarinfo + icolorbar;
  colorbardata *cb_to = NewColorbar(&colorbars);
  UpdateCurrentColorbar(colorbars.colorbarinfo + colorbartype);

  CheckMemory;

  // Copy all of the data from the source colorbar
  memcpy(cb_to, cb_from, sizeof(colorbardata));
  strcpy(cb_to->menu_label, cb_from->menu_label);
  strcat(cb_to->menu_label, "_copy");
  strcpy(cb_label, cb_to->menu_label);
  strcpy(cb_to->colorbar_type, "user defined");
  cb_to->interp = INTERP_LAB;
  cb_to->can_adjust = 1;
  RemapColorbar(cb_to, show_extreme_mindata, rgb_below_min,
                show_extreme_maxdata, rgb_above_max);
  UpdateColorbarDialogs();

  colorbardata *cbnew;

  cbnew = GetColorbar(&colorbars, cb_label);
  if(cbnew != NULL){
    colorbartype = cbnew - colorbars.colorbarinfo;
  }
  GLUISetColorbarListEdit(colorbartype);
  GLUISetColorbarListBound(colorbartype);
  return colorbartype;
}

/* ------------------ DrawVerticalColorbarReg ------------------------ */

void DrawColorbarReg(scalebar *sbar, quad_position pos, int horizontal,
                     color_options *options) {
  // TODO: we aren't rendering stepped and lines properly
  colorbardata *cbi = sbar->colorbar;

  // If there is a selected contour, find which the indices where we should
  // start switching to the contour and which we should stop.
  int selection_start_index = -1;
  int selection_end_index = -1;
  if(sbar->has_selected) {
    // Selected value is a value in [0,1].
    float selected_value = sbar->selected_value;
    // Scale this as per the power law if required. TODO: the current
    // behaviour is unlikely to be what we want as we only want the power law
    // acting on real values, not fractions like this.
    if(sbar->has_power_law) {
      selected_value = pow(selected_value, sbar->power_law_value);
    }
    // Convert that to a colorbar index value, an integer in the range
    // [0,MAXRGB-1].
    int selected_index = (int)lroundf(selected_value * ((float)(MAXRGB - 1)));
    // That is only a single value, we need to color a range which is a
    // specified width around that value.
    selection_start_index = selected_index - sbar->selection_width;
    selection_end_index = selected_index + sbar->selection_width;
  }
  // There are two different highlight colors used depending on whether use_bw
  // is true.
  float highlight_black[3] = {0.0, 0.0, 0.0};
  float highlight_red[3] = {1.0, 0.0, 0.0};
  const float *contour_color =
      options->setbw == 1 ? highlight_red : highlight_black;
  float alpha =
      options->use_transparency_data ? options->transparent_level : 1.0;

  glBegin(GL_QUADS);
#define N_STEPS 11
  switch(options->contour_type) {
    case LINE_CONTOURS:
  //   for(int n = 0; n < MAXRGB; n++) {
  //     rgb_full_temp_local[n][3] = rgba[n][3];
  //     rgba[n][3] = 0;
  //   }

  //   int width;
  //   width = (int)(256.0 / 10.0);
  //   for(int n = 0; n < 11; n++) {
  //     int cbmin, cbmax, j;

  //     cbmin = CLAMP(n * width, 0, 255);
  //     cbmax = CLAMP(cbmin + options->colorbar_linewidth, 0, 255);
  //     cbmin = CLAMP(cbmax - options->colorbar_linewidth, 0, 255);
  //     for(j = cbmin; j <= cbmax; j++) {
  //       rgba[j][3] = rgb_full_temp_local[j][3];
  //     }
  //   }

  // Width is the distance between lines
  int  width = (int)((float)MAXRGB / (float)(N_STEPS-1));
  // fprintf(stderr,"width: %d\n",width);
  for(int i = 0; i < MAXRGB-1; i++) {
      if(cbi->colorbar_alpha[i] == 0 || cbi->colorbar_alpha[i + 1] == 0)
        continue;
      // int cbmin = CLAMP(i * width, 0, 255);
      // int cbmax = CLAMP(cbmin + options->colorbar_linewidth, 0, 255);
      // cbmin = CLAMP(cbmax - options->colorbar_linewidth, 0, 255);
      // If not within a certain distance of a line, skip. Currently it only hights the exact value
      float delta = fmodf((float)i,(float)width);
      // TODO: this is still not quite right as it doesn't deal with endpoints correctly.
      if (ABS(delta)>2.5)continue;
      // Is this index in the selected contour range
      int start_in_selection =
          i >= selection_start_index && i <= selection_end_index;
      // Is the next index in the selected contour range
      int end_in_selection =
          i + 1 >= selection_start_index && i + 1 <= selection_end_index;
      // The color at this step
      const float *rgb_cb =
          start_in_selection ? contour_color : cbi->colorbar_rgb + 3 * i;
      // The color at the next step
      const float *rgb_cb_next =
          end_in_selection ? contour_color : cbi->colorbar_rgb + 3 * (i + 1);

      float start = MIX2(i, MAXRGB - 1, pos.end, pos.start);
      float end = MIX2(i + 1, MAXRGB - 1, pos.end, pos.start);

      // if(colorbar_flip == 1) {
      //   {
      //     int nnn;

      //     for(int n = 0; n < MAXRGB; n++) {
      //       rgb_full_temp_local[n][0] = rgba[n][0];
      //       rgb_full_temp_local[n][1] = rgba[n][1];
      //       rgb_full_temp_local[n][2] = rgba[n][2];
      //       rgb_full_temp_local[n][3] = rgba[n][3];
      //     }
      //     for(int n = 0; n < MAXRGB; n++) {
      //       nnn = MAXRGB - 1 - n;
      //       rgba[nnn][0] = rgb_full_temp_local[n][0];
      //       rgba[nnn][1] = rgb_full_temp_local[n][1];
      //       rgba[nnn][2] = rgb_full_temp_local[n][2];
      //       rgba[nnn][3] = rgb_full_temp_local[n][3];
      //     }
      //   }
      // }

      if(horizontal) {
        // Start of the colorbar
        glColor4f(rgb_cb[0], rgb_cb[1], rgb_cb[2], alpha);
        glVertex2f(start, pos.left);
        glVertex2f(start, pos.right);
        // End of the colorbar
        glColor4f(rgb_cb_next[0], rgb_cb_next[1], rgb_cb_next[2], alpha);
        glVertex2f(end, pos.right);
        glVertex2f(end, pos.left);
      }
      else {
        // Start of the colorbar
        glColor4f(rgb_cb[0], rgb_cb[1], rgb_cb[2], alpha);
        glVertex2f(pos.left, start);
        glVertex2f(pos.right, start);
        // End of the colorbar
        glColor4f(rgb_cb_next[0], rgb_cb_next[1], rgb_cb_next[2], alpha);
        glVertex2f(pos.right, end);
        glVertex2f(pos.left, end);
      }
    }
    break;
  case STEPPED_CONTOURS:
    for(int i = 0; i < N_STEPS-1; i++) {
      if(cbi->colorbar_alpha[i] == 0 || cbi->colorbar_alpha[i + 1] == 0)
        continue;
      // Is this index in the selected contour range
      int start_in_selection =
          i >= selection_start_index && i <= selection_end_index;
      // Is the next index in the selected contour range
      int end_in_selection =
          i + 1 >= selection_start_index && i + 1 <= selection_end_index;
      // TODO: we should switch this to linear interpolation. The value of 25.4
      // here is to match previous behaviour
      float step = 25.4;
      // int step = (float)MAXRGB/(float)N_STEPS;
      int current = i*step;
      int next =  (i+1)*step;
      int mid = (current+next)/2;
      const float *stepped_color = cbi->colorbar_rgb + 3 * mid;

      // TODO: this code is more like linear interpolation
      // const float *raw_color_start = cbi->colorbar_rgb + 3 * i;
      // const float *raw_color_end = cbi->colorbar_rgb + 3 * (i+1);
      // float stepped_color[3];
      // stepped_color[0] = (raw_color_start[0]+raw_color_end[0])/2.0;
      // stepped_color[1] = (raw_color_start[1]+raw_color_end[1])/2.0;
      // stepped_color[2] = (raw_color_start[2]+raw_color_end[2])/2.0;

      // The color at this step
      const float *rgb_cb =
          start_in_selection ? contour_color : stepped_color;
      // The color at the next step
      const float *rgb_cb_next =
          end_in_selection ? contour_color : stepped_color;

      float start = MIX2(i, N_STEPS - 1, pos.end, pos.start);
      float end = MIX2(i+1, N_STEPS - 1, pos.end, pos.start);

      if(horizontal) {
        // Start of the colorbar
        glColor4f(rgb_cb[0], rgb_cb[1], rgb_cb[2], alpha);
        glVertex2f(start, pos.left);
        glVertex2f(start, pos.right);
        // End of the colorbar
        glColor4f(rgb_cb_next[0], rgb_cb_next[1], rgb_cb_next[2], alpha);
        glVertex2f(end, pos.right);
        glVertex2f(end, pos.left);
      }
      else {
        // Start of the colorbar
        glColor4f(rgb_cb[0], rgb_cb[1], rgb_cb[2], alpha);
        glVertex2f(pos.left, start);
        glVertex2f(pos.right, start);
        // End of the colorbar
        glColor4f(rgb_cb_next[0], rgb_cb_next[1], rgb_cb_next[2], alpha);
        glVertex2f(pos.right, end);
        glVertex2f(pos.left, end);
      }
    }
    break;
  case SHADED_CONTOURS:
  default:
    for(int i = 0; i < MAXRGB - 1; i++) {
      if(cbi->colorbar_alpha[i] == 0 || cbi->colorbar_alpha[i + 1] == 0)
        continue;
      // Is this index in the selected contour range
      int start_in_selection =
          i >= selection_start_index && i <= selection_end_index;
      // Is the next index in the selected contour range
      int end_in_selection =
          i + 1 >= selection_start_index && i + 1 <= selection_end_index;
      // The color at this step
      const float *rgb_cb =
          start_in_selection ? contour_color : cbi->colorbar_rgb + 3 * i;
      // The color at the next step
      const float *rgb_cb_next =
          end_in_selection ? contour_color : cbi->colorbar_rgb + 3 * (i + 1);

      float start = MIX2(i, MAXRGB - 1, pos.end, pos.start);
      float end = MIX2(i + 1, MAXRGB - 1, pos.end, pos.start);

      // if(colorbar_flip == 1) {
      //   {
      //     int nnn;

      //     for(int n = 0; n < MAXRGB; n++) {
      //       rgb_full_temp_local[n][0] = rgba[n][0];
      //       rgb_full_temp_local[n][1] = rgba[n][1];
      //       rgb_full_temp_local[n][2] = rgba[n][2];
      //       rgb_full_temp_local[n][3] = rgba[n][3];
      //     }
      //     for(int n = 0; n < MAXRGB; n++) {
      //       nnn = MAXRGB - 1 - n;
      //       rgba[nnn][0] = rgb_full_temp_local[n][0];
      //       rgba[nnn][1] = rgb_full_temp_local[n][1];
      //       rgba[nnn][2] = rgb_full_temp_local[n][2];
      //       rgba[nnn][3] = rgb_full_temp_local[n][3];
      //     }
      //   }
      // }

      if(horizontal) {
        // Start of the colorbar
        glColor4f(rgb_cb[0], rgb_cb[1], rgb_cb[2], alpha);
        glVertex2f(start, pos.left);
        glVertex2f(start, pos.right);
        // End of the colorbar
        glColor4f(rgb_cb_next[0], rgb_cb_next[1], rgb_cb_next[2], alpha);
        glVertex2f(end, pos.right);
        glVertex2f(end, pos.left);
      }
      else {
        // Start of the colorbar
        glColor4f(rgb_cb[0], rgb_cb[1], rgb_cb[2], alpha);
        glVertex2f(pos.left, start);
        glVertex2f(pos.right, start);
        // End of the colorbar
        glColor4f(rgb_cb_next[0], rgb_cb_next[1], rgb_cb_next[2], alpha);
        glVertex2f(pos.right, end);
        glVertex2f(pos.left, end);
      }
    }
  }

  glEnd();
  if(options->show_extreme_mindata || options->show_extreme_maxdata) {
    float barmid = (pos.right + pos.left) / 2.0;
    glEnable(GL_POLYGON_SMOOTH);
    if(options->show_extreme_mindata) {
      glBegin(GL_TRIANGLES);
      glColor4f(options->rgb_below_min[0], options->rgb_below_min[1],
                options->rgb_below_min[2], alpha);
      if(horizontal) {
        glVertex2f(pos.start, pos.right);
        glVertex2f(pos.start, pos.left);
        glVertex2f(pos.start - 0.866 * hcolorbar_delta, barmid);
      }
      else {
        glVertex2f(pos.left, pos.start);
        glVertex2f(barmid, pos.start - 0.866 * vcolorbar_delta);
        glVertex2f(pos.right, pos.start);
      }
      glEnd();
    }
    if(options->show_extreme_maxdata) {
      glBegin(GL_TRIANGLES);
      glColor4f(options->rgb_above_max[0], options->rgb_above_max[1],
                options->rgb_above_max[2], alpha);
      if(horizontal) {
        glVertex2f(pos.end, pos.left);
        glVertex2f(pos.end, pos.right);
        glVertex2f(pos.end + 0.866 * hcolorbar_delta, barmid);
      }
      else {
        glVertex2f(pos.right, pos.end);
        glVertex2f(barmid, pos.end + 0.866 * vcolorbar_delta);
        glVertex2f(pos.left, pos.end);
      }
      glEnd();
    }
    glDisable(GL_POLYGON_SMOOTH);
  }
}

void DrawHorizontalColorbarReg(scalebar *sbar, quad_position pos,
                               color_options *options) {
  DrawColorbarReg(sbar, pos,   1, options);
}

void DrawVerticalColorbarReg(scalebar *sbar, quad_position pos,
                             color_options *options) {
  DrawColorbarReg(sbar, pos,   0, options);
}

#define COLORBAR_PART 0
#define COLORBAR_SLICE 1
#define COLORBAR_ISO      2
#define COLORBAR_BOUNDARY 3
#define COLORBAR_PLOT3D   4
#define COLORBAR_ZONE     5
#define COLORBAR_HVACDUCT 6
#define COLORBAR_HVACNODE 7

/* ------------------ UpdateShowSliceColorbar ------------------------ */

void UpdateShowColorbar(int *showcfast_arg, int *show_slice_colorbar_arg,
  int *show_hvacduct_colorbar_arg, int *show_hvacnode_colorbar_arg){
  int showcfast_local = 0;
  int show_slice_colorbar_local = 0;

  if(global_scase.hvaccoll.hvacductvar_index >= 0)*show_hvacduct_colorbar_arg = 1;
  if(global_scase.hvaccoll.hvacnodevar_index >= 0)*show_hvacnode_colorbar_arg = 1;
  if(showzone==1&&zonecolortype==ZONETEMP_COLOR)showcfast_local = 1;
  if(showslice==1||(showcfast_local==0&&showvslice==1&&vslicecolorbarflag==1))show_slice_colorbar_local = 1;
  if(show_slice_colorbar_local==1&&showcfast_local==1&&strcmp(slicebounds[slicefile_labelindex].label->shortlabel, "TEMP")==0)show_slice_colorbar_local=0;
  *showcfast_arg = showcfast_local;
  *show_slice_colorbar_arg = show_slice_colorbar_local;
}

/* ------------------ CountColorbars ------------------------ */

int CountColorbars(void){
  int count = 0;
  int i;
  int showcfast_local = 0;
  int show_slice_colorbar_local = 0;
  int show_hvacduct_colorbar_local = 0;
  int show_hvacnode_colorbar_local = 0;

  UpdateShowColorbar(&showcfast_local, &show_slice_colorbar_local,
    &show_hvacduct_colorbar_local, &show_hvacnode_colorbar_local);

  for(i=0; i< N_COLORBARS; i++){
    hcolorbar_vis[i]=-1;
  }
  if(show_hvacduct_colorbar_local == 1){
    hcolorbar_vis[COLORBAR_HVACDUCT] = count + 2;
    count++;
  }
  if(show_hvacnode_colorbar_local == 1){
    hcolorbar_vis[COLORBAR_HVACNODE] = count + 2;
    count++;
  }
  if(showsmoke==1){
    hcolorbar_vis[COLORBAR_PART]=count+2;
    count++;
  }
  if(show_slice_colorbar_local==1){
    hcolorbar_vis[COLORBAR_SLICE]=count+2;
    count++;
  }
  if(showiso_colorbar == 1){
    hcolorbar_vis[COLORBAR_ISO]=count+2;
    count++;
  }
  if(showpatch == 1 && wall_cell_color_flag == 0){
    hcolorbar_vis[COLORBAR_BOUNDARY]=count+2;
    count++;
  }
  if(showplot3d == 1){
    hcolorbar_vis[COLORBAR_PLOT3D]=count+2;
    count++;
  }
  if(showcfast_local==1){
    hcolorbar_vis[COLORBAR_ZONE]=count+2;
    count++;
  }
  return count;
}

/* ------------------ DrawHorizontalColorbars ------------------------ */

void DrawHorizontalColorbars(float rgb_full_local[MAXRGB][4]){
  int doit=0;
  int showcfast_local = 0;
  int show_slice_colorbar_local = 0;
  int show_hvacduct_colorbar_local = 0;
  int show_hvacnode_colorbar_local = 0;

  UpdateShowColorbar(&showcfast_local, &show_slice_colorbar_local,
    & show_hvacduct_colorbar_local, &show_hvacnode_colorbar_local);

  CountColorbars();

  if(vis_colorbar==hcolorbar_vis[COLORBAR_SLICE]){
    if(show_slice_colorbar_local == 1)doit=1;
  }
  else if(show_hvacduct_colorbar_local==1 || show_hvacnode_colorbar_local == 1){
    doit = 1;
  }
  else if(vis_colorbar==hcolorbar_vis[COLORBAR_BOUNDARY]){
    if(showpatch == 1 && wall_cell_color_flag == 0)doit=1;
  }
  else if(vis_colorbar==hcolorbar_vis[COLORBAR_PLOT3D]){
    if(showplot3d==1)doit=1;
  }
  else if(vis_colorbar==hcolorbar_vis[COLORBAR_ZONE]){
    if(showcfast_local==1)doit=1;
  }
  else if(vis_colorbar==hcolorbar_vis[COLORBAR_PART]){
    if(showsmoke==1&&parttype!=0)doit=1;
  }
  else if(vis_colorbar==hcolorbar_vis[COLORBAR_ISO]){
    if(showiso_colorbar)doit=1;
  }
  else{
    doit=1;
  }
  if(doit==0)return;

  SNIFF_ERRORS("before horizontal colorbar");
  CheckMemory;

    // -------------- draw plot3d colorbars ------------

  if(showplot3d == 1 && contour_type == STEPPED_CONTOURS){
    int i;
    float right_hat;

    right_hat = hcolorbar_right_pos*(float)(global_scase.nrgb - 3) / (float)(global_scase.nrgb - 2)+hcolorbar_left_pos/(float)(global_scase.nrgb-2);

    glBegin(GL_QUADS);
    for(i = 0; i < global_scase.nrgb - 2; i++){
      float *rgb_plot3d_local;
      float xleft, xright;

      rgb_plot3d_local = rgb_plot3d_contour[i];

      xleft = MIX2(i, global_scase.nrgb - 3, right_hat, hcolorbar_left_pos);
      xright = MIX2(i + 1, global_scase.nrgb - 3, right_hat, hcolorbar_left_pos);

      if(rgb_plot3d_local[3] != 0.0){
        glColor4fv(rgb_plot3d_local);
        glVertex2f(xleft, hcolorbar_down_pos);
        glVertex2f(xright, hcolorbar_down_pos);
        glVertex2f(xright, hcolorbar_top_pos);
        glVertex2f(xleft, hcolorbar_top_pos);
      }
    }
    glEnd();
    if(show_extreme_mindata == 1 || show_extreme_maxdata == 1){
      float barmid;
      float *rgb_plot3d_local;
      float xleft, xright;

      rgb_plot3d_local = rgb_plot3d_contour[global_scase.nrgb - 2];
      barmid = (hcolorbar_down_pos + hcolorbar_top_pos) / 2.0;
      i = -1;
      xright = MIX2(i + 0.5, global_scase.nrgb - 3, hcolorbar_right_pos, hcolorbar_left_pos);
      xleft  = MIX2(i + 1, global_scase.nrgb - 3, hcolorbar_right_pos, hcolorbar_left_pos);

      if(have_extreme_mindata == 1 || have_extreme_maxdata == 1)glEnable(GL_POLYGON_SMOOTH);

      if(show_extreme_mindata == 1 && have_extreme_mindata == 1 && rgb_plot3d_local[3] != 0.0){
        glBegin(GL_TRIANGLES);
        glColor4fv(rgb_plot3d_local);

        glVertex2f(xleft, hcolorbar_down_pos);
        glVertex2f(xleft, hcolorbar_top_pos);
        glVertex2f(xright, barmid);
        glEnd();
      }

      i = global_scase.nrgb - 2;
      xleft = MIX2(i, global_scase.nrgb - 3, hcolorbar_right_pos, hcolorbar_left_pos);
      xright = MIX2(i + 0.5, global_scase.nrgb - 3, hcolorbar_right_pos, hcolorbar_left_pos);

      rgb_plot3d_local = rgb_plot3d_contour[global_scase.nrgb - 1];
      if(show_extreme_maxdata == 1 && have_extreme_maxdata == 1 && rgb_plot3d_local[3] != 0.0){
        glBegin(GL_TRIANGLES);
        glColor4fv(rgb_plot3d_local);
        glVertex2f(xleft, hcolorbar_down_pos);
        glVertex2f(xleft, hcolorbar_top_pos);
        glVertex2f(xright, barmid);
        glEnd();
      }
      if(have_extreme_mindata == 1 || have_extreme_maxdata == 1)glDisable(GL_POLYGON_SMOOTH);
    }
  }
  else {

    // -------------- draw all other colorbars ------------

    quad_position colorbar_pos = {0};
    colorbar_pos.start = hcolorbar_left_pos;
    colorbar_pos.left = hcolorbar_top_pos;
    colorbar_pos.right = hcolorbar_down_pos;
    colorbar_pos.end = hcolorbar_right_pos;
    color_options options = {0};
    options.contour_type = contour_type;
    options.use_transparency_data = use_transparency_data;
    options.transparent_level = transparent_level;
    options.colorbar_flip = colorbar_flip;
    options.colorbar_linewidth = colorbar_linewidth;
    options.colorbar_shift = colorbar_shift;
    options.colorbar_selection_width = colorbar_selection_width;
    options.setbw = setbw;
    options.show_extreme_mindata = show_extreme_mindata;
    options.show_extreme_maxdata = show_extreme_maxdata;
    memcpy(options.rgb_below_min, rgb_below_min, sizeof(unsigned char[3]));
    memcpy(options.rgb_above_max, rgb_above_max, sizeof(unsigned char[3]));
    DrawHorizontalColorbarReg(GetGlobalScalebar(), colorbar_pos, &options);
  }
}

/* ------------------ DrawVerticalColorbars ------------------------ */

void DrawVerticalColorbars(int vcolorbar_top_pos_local,
                           int vcolorbar_down_pos_local,
                           float rgb_full_local[MAXRGB][4]) {
  int i;
  int showcfast_local = 0;
  int show_slice_colorbar_local = 0;
  int show_hvacduct_colorbar_local = 0;
  int show_hvacnode_colorbar_local = 0;

  UpdateShowColorbar(&showcfast_local, &show_slice_colorbar_local,
    &show_hvacduct_colorbar_local, &show_hvacnode_colorbar_local);

  // -------------- compute columns where left labels will occur ------------

  if(showiso_colorbar==1||
    (showsmoke==1&&parttype!=0)|| show_slice_colorbar_local==1||
    (showpatch==1&&wall_cell_color_flag==0)||
    showcfast_local==1||show_hvacduct_colorbar_local==1||show_hvacnode_colorbar_local == 1 ||
    showplot3d==1){

    SNIFF_ERRORS("before vertical colorbar");
    CheckMemory;

    // -------------- draw plot3d colorbars ------------

    if(showplot3d==1&&contour_type==STEPPED_CONTOURS){
      // TODO: why are stpped plot3d contours rendered differently?
      float top_hat;

      top_hat = vcolorbar_top_pos_local*(float)(global_scase.nrgb - 3) / (float)(global_scase.nrgb - 2)+vcolorbar_down_pos_local/(float)(global_scase.nrgb-2);

      glBegin(GL_QUADS);
      for(i = 0; i < global_scase.nrgb-2; i++){
        float *rgb_plot3d_local;
        float ybot, ytop;

        rgb_plot3d_local = rgb_plot3d_contour[i];
        ybot = MIX2(  i,global_scase.nrgb-3,top_hat,vcolorbar_down_pos_local);
        ytop = MIX2(i+1,global_scase.nrgb-3,top_hat,vcolorbar_down_pos_local);

        if(rgb_plot3d_local[3]!=0.0){
          glColor4fv(rgb_plot3d_local);
          glVertex2f((float)vcolorbar_left_pos, ybot);
          glVertex2f(vcolorbar_right_pos,ybot);

          glVertex2f(vcolorbar_right_pos,ytop);
          glVertex2f(vcolorbar_left_pos, ytop);
        }
      }
      glEnd();
      if(show_extreme_mindata==1||show_extreme_maxdata==1){
        float barmid;
        float *rgb_plot3d_local;
        float ybot, ytop;

        rgb_plot3d_local = rgb_plot3d_contour[global_scase.nrgb-2];
        barmid = (vcolorbar_left_pos+vcolorbar_right_pos)/2.0;
        i=-1;
        ytop = MIX2(i+0.5,global_scase.nrgb-3,vcolorbar_top_pos_local,vcolorbar_down_pos_local);
        ybot = MIX2(i+1,global_scase.nrgb-3,vcolorbar_top_pos_local,vcolorbar_down_pos_local);

        if(have_extreme_mindata==1||have_extreme_maxdata==1)glEnable(GL_POLYGON_SMOOTH);

        if(show_extreme_mindata==1&&have_extreme_mindata==1&&rgb_plot3d_local[3]!=0.0){
          glBegin(GL_TRIANGLES);
          glColor4fv(rgb_plot3d_local);

          glVertex2f(vcolorbar_left_pos,ybot);
          glVertex2f(barmid,ytop);
          glVertex2f(vcolorbar_right_pos,ybot);
          glEnd();
        }

        i=global_scase.nrgb-2;
        ybot = MIX2(i,global_scase.nrgb-3,vcolorbar_top_pos_local,vcolorbar_down_pos_local);
        ytop = MIX2(i+0.5,global_scase.nrgb-3,vcolorbar_top_pos_local,vcolorbar_down_pos_local);

        rgb_plot3d_local = rgb_plot3d_contour[global_scase.nrgb-1];
        if(show_extreme_maxdata==1&&have_extreme_maxdata==1&&rgb_plot3d_local[3]!=0.0){
          glBegin(GL_TRIANGLES);
          glColor4fv(rgb_plot3d_local);
          glVertex2f(vcolorbar_left_pos, ybot);
          glVertex2f(vcolorbar_right_pos,ybot);
          glVertex2f(barmid, ytop);
          glEnd();
        }
        if(have_extreme_mindata==1||have_extreme_maxdata==1)glDisable(GL_POLYGON_SMOOTH);
      }
    }
    else{

      // -------------- draw all other colorbars ------------
      quad_position colorbar_pos = {0};
      colorbar_pos.start = vcolorbar_down_pos_local;
      colorbar_pos.left = vcolorbar_left_pos;
      colorbar_pos.right = vcolorbar_right_pos;
      colorbar_pos.end = vcolorbar_top_pos_local;
      color_options options = {0};
      options.contour_type = contour_type;
      options.use_transparency_data = use_transparency_data;
      options.transparent_level = transparent_level;
      options.colorbar_flip = colorbar_flip;
      options.colorbar_linewidth = colorbar_linewidth;
      // options.colorbar_index = colorbar_index;
      options.colorbar_shift = colorbar_shift;
      options.colorbar_selection_width = colorbar_selection_width;
      options.setbw = setbw;
      options.show_extreme_mindata = show_extreme_mindata;
      options.show_extreme_maxdata = show_extreme_maxdata;
      memcpy(options.rgb_below_min, rgb_below_min, sizeof(unsigned char[3]));
      memcpy(options.rgb_above_max, rgb_above_max, sizeof(unsigned char[3]));
      DrawVerticalColorbarReg(GetGlobalScalebar(), colorbar_pos, &options);
    }
  }
}

int tiso() {
  if(visTimeIso == 1) {
    for(int i = 0; i < global_scase.nisoinfo; i++) {
      isodata *isoi = global_scase.isoinfo + i;
      if(isoi->loaded == 0) continue;
      if(isoi->display == 1 && isoi->type == iisotype) {
        if(isoi->dataflag == 1) {
          return 1;
        }
      }
    }
  }
  return 0;
}

int GetStartEndBndf(float *start, float *end) {
  /* -------------- boundary left labels ------------ */
  *start = boundarylevels256[0];
  *end = boundarylevels256[255];
  return 0;
}

// TODO: this should be able to handle multiple scale bars being set.
/**
 * @brief Depending on the loaded/selected data, determine the values of the
 * data at the start and end of the shown range. This may be in the form lowest
 * to highest or highest to lowest depending on the data and configuration.
 *
 * @param start A location to store the start value to.
 * @param end A location to store the end value to.
 * @return zero on success, non-zero on error.
 */
int GetStartEnd(float *start, float *end) {
  int showcfast_local = 0;
  int show_slice_colorbar_local = 0;
  int show_hvacduct_colorbar_local = 0;
  int show_hvacnode_colorbar_local = 0;

  UpdateShowColorbar(&showcfast_local, &show_slice_colorbar_local,
                     &show_hvacduct_colorbar_local,
                     &show_hvacnode_colorbar_local);

  // if(showiso_colorbar == 1) {
    static float iso_valmin_prev=9999999;
    static float iso_valmax_prev=-999999;
  if(plotstate == DYNAMIC_PLOTS && tiso() == 1) {
    /* -------------- isosurface left labels ------------ */
    // TODO: these will vary each time
    iso_valmin_prev = MIN(iso_valmin_prev, iso_valmin);
    iso_valmax_prev = MAX(iso_valmax_prev, iso_valmax);
    *start = iso_valmin_prev;
    *end = iso_valmax_prev;
    return 0;
  }
  else if(showsmoke == 1 && parttype != 0) {
    /* -------------- particle left labels ------------ */
    *start = part5propinfo[global_prop_index].partlabelvals[0];
    *end = part5propinfo[global_prop_index].partlabelvals[255];
    return 0;
  }
  else if(show_slice_colorbar_local == 1) {
    /* -------------- slice left labels ------------ */
    boundsdata *sb = slicebounds + slicefile_labelindex;
    *start = sb->levels256[0];
    *end = sb->levels256[255];
    return 0;
  }
  else if(show_hvacnode_colorbar_local == 1 &&
          global_scase.hvaccoll.hvacnodevar_index >= 0) {
    /* -------------- HVAC node left labels ------------ */
    hvacvaldata *hi = global_scase.hvaccoll.hvacnodevalsinfo->node_vars +
                      global_scase.hvaccoll.hvacnodevar_index;
    *start = hi->levels256[0];
    *end = hi->levels256[255];
    return 0;
  }
  else if(show_hvacduct_colorbar_local == 1 &&
          global_scase.hvaccoll.hvacductvar_index >= 0) {
    /* -------------- HVAC duct left labels ------------ */
    hvacvaldata *hi = global_scase.hvaccoll.hvacductvalsinfo->duct_vars +
                      global_scase.hvaccoll.hvacductvar_index;
    *start = hi->levels256[0];
    *end = hi->levels256[255];
    return 0;
  }
  // TODO: for some reason, showpatch isn't defined when we want it to be
  else if(showpatch == 1 && wall_cell_color_flag == 0) {
    /* -------------- boundary left labels ------------ */
    *start = boundarylevels256[0];
    *end = boundarylevels256[255];
    return 0;
  }
  else if(showcfast_local == 1) {
    /* -------------- zone left labels ------------ */
    *start = zonelevels256[0];
    *end = zonelevels256[255];
    return 0;
  }
  else if(showplot3d == 1) {
    /* -------------- plot3d left labels ------------ */
    float *p3lev = p3levels256[plotn - 1];
    *start = p3lev[0];
    *end = p3lev[255];
    return 0;
  }
  return 1;
}

int GetStartEndSlcf(float *start, float *end) {
  /* -------------- slice left labels ------------ */
  boundsdata *sb = slicebounds + slicefile_labelindex;
  *start = sb->levels256[0];
  *end = sb->levels256[255];
  return 0;
}

void CreateTopLabelsBndf(scalebarticks *sbt, top_labels *labels) {
  // -------------- boundary file top labels ------------
  int patchunitclass, patchunittype;
  patchdata *patchi =
      global_scase.patchinfo + global_scase.boundarytypes[iboundarytype];

  strcpy(labels->value_category, "Bndry");
  strcpy(labels->quantity, patchi->label.shortlabel);
  strcpy(labels->units, patchi->label.unit);
  GetUnitInfo(patchi->label.unit, &patchunitclass, &patchunittype);
  if(patchunitclass >= 0 && patchunitclass < nunitclasses) {
    if(patchunittype > 0) {
      strcpy(labels->units,
             unitclasses[patchunitclass].units[patchunittype].unit);
    }
  }
  strcpy(labels->scale_factor, "");
}

/**
 * @brief Populate a top_labels struct with the basic information about a
 * dataset that will be shown by the scale bar.
 *
 * @param[in] sbt The specification of the ticks.
 * @param[out] labels A location to store the lavel data.
 */
void CreateTopLabels(scalebarticks *sbt, top_labels *labels) {

  int showcfast_local = 0;
  int show_slice_colorbar_local = 0;
  int show_hvacduct_colorbar_local = 0;
  int show_hvacnode_colorbar_local = 0;

  UpdateShowColorbar(&showcfast_local, &show_slice_colorbar_local,
                     &show_hvacduct_colorbar_local,
                     &show_hvacnode_colorbar_local);

  if(plotstate == DYNAMIC_PLOTS && tiso() == 1) {
    // -------------- isosurface top labels ------------
    boundsdata *sb = isobounds + iisottype;
    int isounitclass, isounittype;

    strcpy(labels->value_category, "Iso");
    strcpy(labels->quantity, sb->label->shortlabel);
    strcpy(labels->units, sb->label->unit);
    GetUnitInfo(sb->label->unit, &isounitclass, &isounittype);
    if(isounitclass >= 0 && isounitclass < nunitclasses) {
      if(isounittype > 0) {
        strcpy(sb->label->unit,
               unitclasses[isounitclass].units[isounittype].unit);
      }
    }
    strcpy(labels->scale_factor, "");
  }
  else if(showsmoke == 1 && parttype != 0) {
    // -------------- particle file top labels ------------
    char partunitlabel2[256], partshortlabel2[256];

    strcpy(partshortlabel2, "");
    strcpy(partunitlabel2, "");

    if(parttype == -1) {
      strcpy(partshortlabel2, "temp");
      strcpy(partunitlabel2, (const char *)degC);
    }
    else if(parttype == -2) {
      strcpy(partshortlabel2, "HRRPUV");
      strcpy(partunitlabel2, "kW/m3");
    }
    else {
      if(partshortlabel != NULL) strcpy(partshortlabel2, partshortlabel);
      if(partunitlabel != NULL) strcpy(partunitlabel2, partunitlabel);
    }
    if(parttype != 0) {
      int partunitclass, partunittype;

      strcpy(labels->value_category, "Part");
      if(partshortlabel != NULL) {
        strcpy(labels->quantity, partshortlabel);
      } else {
        strcpy(labels->quantity, "");
      }
      strcpy(labels->units, partunitlabel2);
      GetUnitInfo(partunitlabel, &partunitclass, &partunittype);
      if(partunitclass >= 0 && partunitclass < nunitclasses) {
        if(partunittype >= 0) {
          strcpy(labels->units,
                 unitclasses[partunitclass].units[partunittype].unit);
        }
      }
      strcpy(labels->scale_factor, "");
    }
    // TODO: else clause needed
  }
  else if(show_slice_colorbar_local == 1) {
    // -------------- slice file top labels ------------

    int sliceunitclass, sliceunittype;
    boundsdata *sb = slicebounds + slicefile_labelindex;

    strcpy(labels->value_category, "Slice");
    strcpy(labels->quantity, sb->label->shortlabel);
    strcpy(labels->units, sb->label->unit);
    GetUnitInfo(sb->label->unit, &sliceunitclass, &sliceunittype);
    // Look up the chosen unit type and apply it.
    if(sliceunitclass >= 0 && sliceunitclass < nunitclasses) {
      if(sliceunittype > 0) {
        strcpy(labels->units,
               unitclasses[sliceunitclass].units[sliceunittype].unit);
      }
    }
    strcpy(labels->scale_factor, "");
  }
  else if(show_hvacnode_colorbar_local == 1 &&
          // -------------- HVAC file node top labels ------------
          global_scase.hvaccoll.hvacnodevar_index >= 0) {
    hvacvaldata *hi = global_scase.hvaccoll.hvacnodevalsinfo->node_vars +
                      global_scase.hvaccoll.hvacnodevar_index;
    strcpy(labels->value_category, "HVAC");
    strcpy(labels->subcategory, "node");
    strcpy(labels->quantity, hi->label.shortlabel);
    strcpy(labels->units, hi->label.unit);
    strcpy(labels->scale_factor, "");
  }
  else if(show_hvacduct_colorbar_local == 1 &&
          // -------------- HVAC file duct top labels ------------
          global_scase.hvaccoll.hvacductvar_index >= 0) {
    hvacvaldata *hi = global_scase.hvaccoll.hvacductvalsinfo->duct_vars +
                      global_scase.hvaccoll.hvacductvar_index;
    strcpy(labels->value_category, "HVAC");
    strcpy(labels->subcategory, "duct");
    strcpy(labels->quantity, hi->label.shortlabel);
    strcpy(labels->units, hi->label.unit);
    strcpy(labels->scale_factor, "");
  }
  else if(showpatch == 1 && wall_cell_color_flag == 0) {
    // -------------- boundary file top labels ------------
    int patchunitclass, patchunittype;
    patchdata *patchi =
        global_scase.patchinfo + global_scase.boundarytypes[iboundarytype];

    strcpy(labels->value_category, "Bndry");
    strcpy(labels->quantity, patchi->label.shortlabel);
    strcpy(labels->units, patchi->label.unit);
    GetUnitInfo(patchi->label.unit, &patchunitclass, &patchunittype);
    if(patchunitclass >= 0 && patchunitclass < nunitclasses) {
      if(patchunittype > 0) {
        strcpy(labels->units,
               unitclasses[patchunitclass].units[patchunittype].unit);
      }
    }
    strcpy(labels->scale_factor, "");
  }
  else if(showcfast_local == 1) {
    // -------------- zone top labels ------------
    int zoneunitclass, zoneunittype;
    strcpy(labels->value_category, "Zone");
    strcpy(labels->quantity, "Temp");
    strcpy(labels->units, (const char *)degC);
    GetUnitInfo((const char *)degC, &zoneunitclass, &zoneunittype);
    if(zoneunitclass >= 0 && zoneunitclass < nunitclasses) {
      if(zoneunittype > 0) {
        strcpy(labels->units,
               unitclasses[zoneunitclass].units[zoneunittype].unit);
      }
    }
    strcpy(labels->scale_factor, "");
  }
  else if(showplot3d == 1) {
    // -------------- plot3d top labels ------------
    int plot3dunitclass, plot3dunittype;
    char *quantity_label =
        global_scase.plot3dinfo[0].label[plotn - 1].shortlabel;
    char *units_label = global_scase.plot3dinfo[0].label[plotn - 1].unit;

    strcpy(labels->value_category, "Plot3D");
    strcpy(labels->quantity, quantity_label);
    strcpy(labels->units, units_label);
    GetUnitInfo(units_label, &plot3dunitclass, &plot3dunittype);
    if(plot3dunitclass >= 0 && plot3dunitclass < nunitclasses) {
      if(plot3dunittype > 0) {
        strcpy(labels->units,
               unitclasses[plot3dunitclass].units[plot3dunittype].unit);
      }
    }
    strcpy(labels->scale_factor, "");
  }
}



void AppendScalebarLegend(scalebar *sbar, scalebar_legend *sbl) {
  if(sbar->legends == NULL) {
    NEWMEMORY(sbar->legends, (sbar->n_legends + 1) * sizeof(scalebar_legend));
  }
  else {
    RESIZEMEMORY(sbar->legends,
                 (sbar->n_legends + 1) * sizeof(scalebar_legend));
  }
  CopyScalebarLegend(&sbar->legends[sbar->n_legends], sbl);
  sbar->n_legends++;
}

/**
 * @brief Draw the lines of text that describe (and can be placed adjacent to) a
 * colorbar. This is indepenendent of the location or orientation of the
 * colorbar.
 *
 * @param labels The text to be drawn.
 * @param color The color in which to draw the text.
 */
void DrawTopLabelsLines(top_labels *labels, const GLfloat *color) {
  int offset = VP_vcolorbar.text_height + v_space;
  int current_line = 3;
  OutputBarText(0.0, current_line-- * offset, color, labels->value_category);
  // Only draw the subcategory line if it has content
  if(labels->subcategory[0] != '\0')
    OutputBarText(0.0, current_line-- * offset, color, labels->subcategory);
  OutputBarText(0.0, current_line-- * offset, color, labels->quantity);
  OutputBarText(0.0, current_line-- * offset, color, labels->units);
  OutputBarText(0.0, current_line-- * offset, color, labels->scale_factor);
}

/**
 * @brief Draw the lines of text atop a vertical colorbar, handling the
 * location/translation of the text.
 *
 * @param[in] labels The text to be drawn.
 * @param[in] color The color in which to draw the text.
 * @param[in] left Horizontal position adjustment..
 * @param[in] with_histogram Should a histogram be accounted for? (boolean)
 */
void DrawVerticalTopLabels(top_labels *labels, const GLfloat *color,
                           int left, int with_histogram) {
  glPushMatrix();
  glTranslatef(vcolorbar_left_pos - colorbar_label_width,
               vcolorbar_top_pos + v_space + vcolorbar_delta, 0.0);
  glTranslatef(-left * (colorbar_label_width + h_space), 0.0, 0.0);
  if(with_histogram) glTranslatef(colorbar_label_width / 2.0, 0.0, 0.0);
  DrawTopLabelsLines(labels, color);
  glPopMatrix();
}

/**
 * @brief Draw the lines of text atop a vertical colorbar, handling all of the
 * details. The drawn text will vary depending on what has been loaded.
 *
 * @param[in] labels The text to be drawn.
 */
void DrawVerticalColorbarRegLabelsTopLabels(top_labels *labels, int leftslice) {
  GLfloat *foreground_color;
  foreground_color = &(foregroundcolor[0]);
  DrawVerticalTopLabels(labels, foreground_color, leftslice, 0);
}

void SetScalebarSelect(scalebar *sbar, float fract) {
  if (fract >=0) {
    sbar->has_selected = 1;
    sbar->selected_value = fract;
    sbar->selection_width = colorbar_selection_width;
  } else {
    sbar->has_selected = 0;
    sbar->selected_value = -1.0;
  }
}

void SetScalebarPowerLaw(scalebar *sbar, float shift) {
  if (shift >=0) {
    sbar->has_power_law = 1;
    sbar->power_law_value = shift;
  } else {
    sbar->has_power_law = 0;
    sbar->power_law_value = -1.0;
  }
}

scalebar *GetGlobalScalebar() {
  // TODO: global_scalebar shouldn't be NULL if smokeview isn't configured for it.
  // Create or update the scalebar
  if(global_scalebar == NULL) {
    NEWMEMORY(global_scalebar, sizeof(scalebar));
    memset(global_scalebar, 0, sizeof(scalebar));
  }
  return global_scalebar;
}

void CreateScalebar(scalebar *sbar) {
  scalebarticks sbt = {0};
  float tttmin;
  float tttmax;
  // TODO: what if we can't get start and end
  if (GetStartEnd(&tttmin, &tttmax)) {
    fprintf(stderr, "could not load min/max");
    return;
  }
  int unitclass, unittype;
  // TODO: this is just referring to slices, is that the right thing? Sometimes
  // we might be looking at a boundary. This is almost certainly wrong as we're
  // applying this to Isosurface, HVAC, and Plot3d. This is where a uniform
  // definition of scalebars is useful
  if (slicefile_labelindex >= 0) {
    boundsdata *sb = slicebounds + slicefile_labelindex;
    if (sb != NULL) {
      GetUnitInfo(sb->label->unit, &unitclass, &unittype);
      // Scale for different units
      if(unitclass >= 0 && unitclass < nunitclasses && unittype > 0) {
        tttmin = ConvertUnits(unitclasses[unitclass].units[unittype], tttmin);
        tttmax = ConvertUnits(unitclasses[unitclass].units[unittype], tttmax);
      }
    }
  }
  if(MakeUniformScalebarTicks(&sbt, tttmin, tttmax, global_scase.nrgb - 1, 4,
                              0,colorbar_shift)) {
    fprintf(stderr, "couldn't create scalebar ticks");
    return;
  }
  // float ticks[5] = {20.0, 100.0, 120.0, 160.0, 235.0};
  // MakeNonUniformScalebarTicks(&sbt, ticks, 5, 20.0, 275.0, 3, 0);
  top_labels tplbs = {0};
  CreateTopLabels(&sbt, &tplbs);

  scalebar_legend *sbl = NewScalebarLegend();
  sbl->labels = tplbs;
  sbl->ticks = sbt;
  AppendScalebarLegend(sbar,  sbl);
  // AppendScalebarLegend copied the data and didn't keep it, so we can free it.
  ClearScalebarLegend(sbl);
  FREEMEMORY(sbl);
}

void ClearScalebar( scalebar *sbar) {
  for (int i = 0; i< sbar->n_legends ;i++) {
    ClearScalebarLegend(&sbar->legends[i]);
  }
  FREEMEMORY(sbar->legends);
  sbar->n_legends=0;
}

// Turns scalebar_def into scalebar
void RenderScalebar(scalebar_def *sbar_def, scalebar *sbar) {
  ClearScalebar(sbar);
  if(sbar_def->slcf_legend) {
    AppendScalebarLegend(sbar, sbar_def->slcf_legend);
  }
  if(sbar_def->bndf_legend) {
    AppendScalebarLegend(sbar, sbar_def->bndf_legend);
  }
  // TODO: add the other types
  sbar->colorbar = sbar_def->colorbar;
}

void UpdateScalebar(scalebar_def *sbar) {
  if(global_scalebar_def->slcf_legend != NULL) {
    UpdateScalebarSlcf(global_scalebar_def);
  }
  if(global_scalebar_def->bndf_legend != NULL) {
    UpdateScalebarBndf(global_scalebar_def);
  }
}

void UpdateScalebarSlcf(scalebar_def *sbar) {
    scalebarticks sbt = {0};
  float tttmin;
  float tttmax;
  // TODO: what if we can't get start and end
  if(GetStartEndSlcf(&tttmin, &tttmax)) {
    fprintf(stderr, "could not load min/max");
    return;
  }
  int unitclass, unittype;
  // TODO: this is just referring to slices, is that the right thing? Sometimes we might be looking at a boundary
  boundsdata *sb = slicebounds + slicefile_labelindex;
  GetUnitInfo(sb->label->unit, &unitclass, &unittype);
  // Scale for different units
  if(unitclass >= 0 && unitclass < nunitclasses && unittype > 0) {
    tttmin = ConvertUnits(unitclasses[unitclass].units[unittype], tttmin);
    tttmax = ConvertUnits(unitclasses[unitclass].units[unittype], tttmax);
  }
  if(MakeUniformScalebarTicks(&sbt, tttmin, tttmax, global_scase.nrgb - 1, 4,
                              0,colorbar_shift)) {
    fprintf(stderr, "couldn't create scalebar ticks");
    return;
  }
  // float ticks[5] = {20.0, 100.0, 120.0, 160.0, 235.0};
  // MakeNonUniformScalebarTicks(&sbt, ticks, 5, 20.0, 275.0, 3, 0);
  top_labels tplbs = {0};
  CreateTopLabels(&sbt, &tplbs);

  scalebar_legend *sbl = NewScalebarLegend();
  sbl->labels = tplbs;
  sbl->ticks = sbt;
  ClearScalebarLegend(sbar->slcf_legend);
  FREEMEMORY(sbar->slcf_legend);
  sbar->slcf_legend = sbl;
  // TODO: the scalebar should own its own colorbar rather than having a pointer
  sbar->colorbar = colorbars.colorbarinfo + colorbartype;
}

void UpdateScalebarBndf(scalebar_def *sbar) {
  scalebarticks sbt = {0};
  float tttmin;
  float tttmax;
  // TODO: what if we can't get start and end
  if(GetStartEndBndf(&tttmin, &tttmax)) {
    fprintf(stderr, "could not load min/max");
    return;
  }
  int unitclass, unittype;
  patchdata *patchi =
      global_scase.patchinfo + global_scase.boundarytypes[iboundarytype];
  GetUnitInfo(patchi->label.unit, &unitclass, &unittype);
  // Scale for different units
  if(unitclass >= 0 && unitclass < nunitclasses && unittype > 0) {
    tttmin = ConvertUnits(unitclasses[unitclass].units[unittype], tttmin);
    tttmax = ConvertUnits(unitclasses[unitclass].units[unittype], tttmax);
  }
  if(MakeUniformScalebarTicks(&sbt, tttmin, tttmax, global_scase.nrgb - 1, 4,
                              0,colorbar_shift)) {
    fprintf(stderr, "couldn't create scalebar ticks");
    return;
  }
  // float ticks[5] = {20.0, 100.0, 120.0, 160.0, 235.0};
  // MakeNonUniformScalebarTicks(&sbt, ticks, 5, 20.0, 275.0, 3, 0);
  top_labels tplbs = {0};
  CreateTopLabelsBndf(&sbt, &tplbs);
  scalebar_legend *sbl = NewScalebarLegend();
  sbl->labels = tplbs;
  sbl->ticks = sbt;
  ClearScalebarLegend(sbar->bndf_legend);
  FREEMEMORY(sbar->bndf_legend);
  sbar->bndf_legend = sbl;
  sbar->colorbar = colorbars.colorbarinfo + colorbartype;
}

// TODO: The power-law normalization (or colorbar shift) is only applied to
// slice data, but it is applied to all legends, meaning boundary data wil not
// match
void DrawVerticalColorbarRegLabelsTicks(scalebar *sbar, scalebarticks *sbt,int leftslice, int has_selected, float selected_value) {
  // The foreground_color will be the color of the text
  GLfloat *foreground_color;

  char exp_factor_label[256];

  max_colorbar_label_width = GetStringWidth("123456");

  foreground_color = &(foregroundcolor[0]);
  glPushMatrix();
  glTranslatef(vcolorbar_left_pos - colorbar_label_width,
               -VP_vcolorbar.text_height / 2.0, 0.0);
  glTranslatef(-leftslice * (colorbar_label_width + h_space), 0.0, 0.0);
  // Draw the ticks
  {
    max_colorbar_label_width =
        MAX(max_colorbar_label_width, GetStringWidth(exp_factor_label));
    float delta = ABS((sbt->end_value - sbt->start_value)/(float)sbt->n_ticks);
    for(int i = 0; i < sbt->n_ticks; i++) {
      float value_at_position = sbt->ticks[i];
      // TODO this ticks are set out linearly then transformed, we want the transform first so that
      // ticks are still evenly distributed
       if(sbar->has_power_law){
        value_at_position = SHIFT_VAL(value_at_position, sbt->start_value, sbt->end_value, sbar->power_law_value);
      }
      // Get the vertical position based on the value
      float vert_position = MIX2(value_at_position - sbt->start_value,
                                 sbt->end_value - sbt->start_value,
                                 vcolorbar_top_pos, vcolorbar_down_pos);
      // TODO: this is currently based on value position but it should be based
      // on rendering areas
      float tttval =
        selected_value * (sbt->end_value - sbt->start_value) + sbt->start_value;
      // Apply power-law normalization. This should probably be explicit in the scalebar definition.
      if(sbar->has_power_law){
        tttval = SHIFT_VAL(tttval, sbt->start_value, sbt->end_value, sbar->power_law_value);
      }
      // Don't draw the tick closest to the selected value
      if (has_selected&&ABS(value_at_position-tttval)<0.5*delta)continue;
      OutputBarText(0.0, vert_position, foreground_color, sbt->tick_labels[i]);
      max_colorbar_label_width =
          MAX(max_colorbar_label_width, GetStringWidth(sbt->tick_labels[i]));
    }
  }
  // Draw the highlighted contour value
  if(has_selected){
    // TODO: find a better way to do this, this wouldn't ever be called
    // multithreaded but this isn't clean
    static char  slicecolorlabel_ptr[1024];
    // NEWMEMORY(slicecolorlabel_ptr,1024*sizeof(char));
    float tttval =
    selected_value * (sbt->end_value - sbt->start_value) + sbt->start_value;
    float unshifted_value = tttval;
    // Apply power-law normalization. This should probably be explicit in the scalebar definition.
    if(sbar->has_power_law){
      tttval = SHIFT_VAL(tttval, sbt->start_value, sbt->end_value, sbar->power_law_value);
    }
    // TODO: we need to test colorbar shift
    Float2String(slicecolorlabel_ptr, unshifted_value,ncolorlabel_digits, force_fixedpoint);
    float  vert_position = MIX2(tttval - sbt->start_value, sbt->end_value - sbt->start_value, vcolorbar_top_pos, vcolorbar_down_pos);
    OutputBarText(0.0, vert_position, &(redcolor[0]), slicecolorlabel_ptr);
  }
  glPopMatrix();
}

/**
 * @brief Draw a vertical scalebar.
 *
 * @param sbar The specifiction of the scalebar to draw.
 */
void DrawVerticalScalebar(scalebar *sbar) {
  // TODO: pass the colorbar in as well
  DrawVerticalColorbars(vcolorbar_top_pos, vcolorbar_down_pos, rgb_full);
  int leftslice = 0;
  for(int i = 0; i < sbar->n_legends; i++) {
    scalebar_legend *sbl = &sbar->legends[i];
    DrawVerticalColorbarRegLabelsTicks(
        sbar, &sbl->ticks, leftslice, sbar->has_selected, sbar->selected_value);
    DrawVerticalColorbarRegLabelsTopLabels(&sbl->labels, leftslice);
    leftslice++;
  }
}

void DrawHorizontalColorbarRegLabelsTicks(scalebarticks *sbt) {
  int iposition;

  int sliceflag = 0;
  float *slicefactor = NULL;
  int axis_label_left, axis_label_down;

  GLfloat *foreground_color, *red_color;

  int showcfast_local = 0;
  int show_slice_colorbar_local = 0;
  int show_hvacduct_colorbar_local = 0;
  int show_hvacnode_colorbar_local = 0;

  UpdateShowColorbar(&showcfast_local, &show_slice_colorbar_local,
                     &show_hvacduct_colorbar_local,
                     &show_hvacnode_colorbar_local);

  foreground_color = &(foregroundcolor[0]);
  red_color = &(redcolor[0]);

  // type_label_left = hcolorbar_delta + hcolorbar_right_pos + h_space;
  // type_label_down = 1.5 * VP_vcolorbar.text_height;
  axis_label_left = -colorbar_label_width / 4;
  axis_label_down = hcolorbar_down_pos - (VP_vcolorbar.text_height + v_space);

  float tttval ;
  boundsdata *sb;

  sb = slicebounds + slicefile_labelindex;
  iposition = -1;
  glPushMatrix();
  glTranslatef(axis_label_left, axis_label_down, 0.0);
  if(global_colorbar_index != -1) {
    char slicelabel[256], slicecolorlabel[256];
    char *slicecolorlabel_ptr = NULL;
    float horiz_position;

    tttval = sb->levels256[valindex];
    Float2String(slicelabel, tttval, ncolorlabel_digits, force_fixedpoint);
    slicecolorlabel_ptr = slicelabel;
    if(sliceflag == 1) {
      ScaleFloat2String(tttval, slicecolorlabel, slicefactor,
                        ncolorlabel_digits, force_fixedpoint);
      slicecolorlabel_ptr = slicecolorlabel;
    }
    horiz_position = MIX2(global_colorbar_index, 255, hcolorbar_right_pos,
                          hcolorbar_left_pos);
    iposition = MIX2(global_colorbar_index, 255, global_scase.nrgb - 1, 0);
    OutputBarText(horiz_position, 0.0, red_color, slicecolorlabel_ptr);
  }
  {
    for(int i = 0; i < sbt->n_ticks; i++) {
      float horiz_position = MIX2(sbt->ticks[i] - sbt->start_value,
                                  sbt->end_value - sbt->start_value,
                                  hcolorbar_right_pos, hcolorbar_left_pos);
      if(iposition == i) continue;
      OutputBarText(horiz_position, 0.0, foreground_color, sbt->tick_labels[i]);
    }
  }
  glPopMatrix();
}

/**
 * @brief Draw the lines of text to the right of a horizontal colorbar, handling
 * the location/translation of the text.
 *
 * @param[in] labels The text to be drawn.
 * @param[in] color The color in which to draw the text.
 */
void DrawHorizontalTopLabels(top_labels *labels, const GLfloat *color ) {
  int type_label_left = hcolorbar_delta + hcolorbar_right_pos + h_space;
  int type_label_down = 1.5 * VP_vcolorbar.text_height;

  glPushMatrix();
  glTranslatef(type_label_left, type_label_down, 0.0);
  DrawTopLabelsLines(labels, color);
  glPopMatrix();
}

/**
 * @brief Draw the lines of text to the right of a horizontal colorbar, handling
 * all of the details. The drawn text will vary depending on what has been
 * loaded.
 *
 * @param[in] labels The text to be drawn.
 */
void DrawHorizontalColorbarRegLabelsTopLabels(top_labels *labels) {

  GLfloat *foreground_color ;

  int showcfast_local = 0;
  int show_slice_colorbar_local = 0;
  int show_hvacduct_colorbar_local = 0;
  int show_hvacnode_colorbar_local = 0;

  max_colorbar_label_width = GetStringWidth("123456");

  UpdateShowColorbar(&showcfast_local, &show_slice_colorbar_local,
    &show_hvacduct_colorbar_local, &show_hvacnode_colorbar_local);


  foreground_color = &(foregroundcolor[0]);
  // TODO: should these be mutually exclusive?
  // -------------- isosurface top labels ------------
  if(showiso_colorbar == 1) {
    DrawHorizontalTopLabels(labels, foreground_color  );
  }
  // -------------- particle file top labels ------------
  if(showsmoke == 1 && parttype != 0) {
    DrawHorizontalTopLabels(labels, foreground_color );
  }
  // -------------- slice file top labels ------------
  if(show_slice_colorbar_local == 1) {
    DrawHorizontalTopLabels(labels, foreground_color );
  }
  // -------------- HVAC file node top labels ------------
  if(show_hvacnode_colorbar_local == 1 &&
     global_scase.hvaccoll.hvacnodevar_index >= 0) {
    DrawHorizontalTopLabels(labels, foreground_color );
  }
  // -------------- HVAC file duct top labels ------------
  if(show_hvacduct_colorbar_local == 1 &&
     global_scase.hvaccoll.hvacductvar_index >= 0) {
    DrawHorizontalTopLabels(labels, foreground_color );
  }
  // -------------- boundary file top labels ------------
  if(showpatch == 1 && wall_cell_color_flag == 0) {
    DrawHorizontalTopLabels(labels, foreground_color );
  }
  // -------------- zone top labels ------------
  if(showcfast_local == 1) {
    DrawHorizontalTopLabels(labels, foreground_color );
    max_colorbar_label_width =
        MAX(max_colorbar_label_width, GetStringWidth(labels->scale_factor));
    SNIFF_ERRORS("After ZONE labels");
  }
  // -------------- plot3d top labels ------------
  if(showplot3d == 1) {
    DrawHorizontalTopLabels(labels, foreground_color );
  }
}

void DrawHorizontalScalebar(scalebar *sbar) {
  // TODO: pass the colorbar in as well
  DrawHorizontalColorbars(rgb_full);
  for(int i = 0; i < sbar->n_legends; i++) {
    scalebar_legend *sbl = &sbar->legends[i];
    DrawHorizontalColorbarRegLabelsTicks(&sbl->ticks);
    DrawHorizontalColorbarRegLabelsTopLabels(&sbl->labels);
  }
}
