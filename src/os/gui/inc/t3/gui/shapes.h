#pragma once


#include "t3/core.h"
#include "t3/math2d.h"


typedef struct {
    pt1_t width;
    pt1_t height;
} size2d_t;

typedef struct {
    pt2_t start;
    pt2_t end;
} line2d_t;

typedef struct {
    pt2_t center;
    pt1_t radius;
} circle2d_t;

typedef struct {
    pt2_t top_left;
    pt2_t bottom_right;
} rect2d_t;

typedef struct {
    pt2_t center;
    pt1_t radius;
} ellipse2d_t;
