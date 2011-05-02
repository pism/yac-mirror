static double const common_grid_range[3][2] = {{-180,180},{-90,90},{0,0}};

struct point {
   double x, y;
};

struct line {
   struct point p1, p2;
};

void bisection_search (double const * data, unsigned data_length,
                       double const * axis_data, unsigned axis_length,
                       int * position, int * found);

int check_overlap (int n_corners_src, struct line * const src, 
                   int n_corners_tgt, struct line * const tgt);
