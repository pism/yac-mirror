#define VERBOSE

#include "tests.h"
#include "search.h"

int main (void) {

   {
      //---------------
      // setup
      //---------------
      struct grid_cell A, B;
      double A_x [] = {-16.9189067783954670,
                       -14.8983498405395949,
                       -14.8663077006549429,
                       -16.8935456207927928};
      double A_y [] = {42.6693139217827593,
                       42.6505696135177459,
                       44.1537492302363717,
                       44.1757425575779052};
      double B_x [] = {-15.6117753982543945,
                       -15.0301752090454102,
                       -15.2238006591796875,
                       -15.8087253570556641};
      double B_y [] = {42.9113769531250000,
                       43.0533523559570312,
                       43.4789505004882812,
                       43.3361511230468750};
      enum edge_type edge_type[4] = {GREAT_CIRCLE, GREAT_CIRCLE,
                                     GREAT_CIRCLE, GREAT_CIRCLE};

      A.coordinates_x = A_x;
      A.coordinates_y = A_y;
      A.num_corners = 4;
      A.edge_type = edge_type;
      B.coordinates_x = B_x;
      B.coordinates_y = B_y;
      B.num_corners = 4;
      B.edge_type = edge_type;

      //---------------
      // testing
      //---------------
      if (!new_check_overlap_cells(A,A)) PUT_ERR("error in new_check_overlap_cells(A,A) 1\n")
      if (!new_check_overlap_cells(B,B)) PUT_ERR("error in new_check_overlap_cells(B,B) 1\n")
      if (!new_check_overlap_cells(A,B)) PUT_ERR("error in new_check_overlap_cells(A,B) 1\n")
      if (!new_check_overlap_cells(B,A)) PUT_ERR("error in new_check_overlap_cells(B,A) 1\n")
      if (!check_overlap_cells(A,A)) PUT_ERR("error in check_overlap_cells(A,A) 1\n")
      if (!check_overlap_cells(B,B)) PUT_ERR("error in check_overlap_cells(B,B) 1\n")
      if (!check_overlap_cells(A,B)) PUT_ERR("error in check_overlap_cells(A,B) 1\n")
      if (!check_overlap_cells(B,A)) PUT_ERR("error in check_overlap_cells(B,A) 1\n")
   }

   {
      //---------------
      // setup
      //---------------
      struct grid_cell A, B;
      double A_x [] = {15, 165, 120, 70};
      double A_y [] = {89.5, 89.5, 89, 89};
      double B_x [] = {240, 290, 345, 195};
      double B_y [] = {89, 89, 89.5, 89.5};

      enum edge_type edge_type[4] = {GREAT_CIRCLE, GREAT_CIRCLE,
                                     GREAT_CIRCLE, GREAT_CIRCLE};

      A.coordinates_x = A_x;
      A.coordinates_y = A_y;
      A.num_corners = 4;
      A.edge_type = edge_type;
      B.coordinates_x = B_x;
      B.coordinates_y = B_y;
      B.num_corners = 4;
      B.edge_type = edge_type;

      //---------------
      // testing
      //---------------
      if (!new_check_overlap_cells(A,A)) PUT_ERR("error in new_check_overlap_cells(A,A) 2\n")
      if (!new_check_overlap_cells(B,B)) PUT_ERR("error in new_check_overlap_cells(B,B) 2\n")
      if (new_check_overlap_cells(A,B))  PUT_ERR("error in new_check_overlap_cells(A,B) 2\n")
      if (new_check_overlap_cells(B,A))  PUT_ERR("error in new_check_overlap_cells(B,A) 2\n")
      if (!check_overlap_cells(A,A)) PUT_ERR("error in check_overlap_cells(A,A) 2\n")
      if (!check_overlap_cells(B,B)) PUT_ERR("error in check_overlap_cells(B,B) 2\n")
      if (check_overlap_cells(A,B))  PUT_ERR("error in check_overlap_cells(A,B) 2\n")
      if (check_overlap_cells(B,A))  PUT_ERR("error in check_overlap_cells(B,A) 2\n")
   }

   { // checks a very mean case: these cells only overlap if your use greate circles for
     // connecting the points of cell A (this is not done in the old check_overlap_cells)
      //---------------
      // setup
      //---------------
      struct grid_cell A, B;
      double A_x [] = {240, 290, 345, 195};
      double A_y [] = {89, 89, 89.5, 89.5};
      double B_x [] = {270, 150, 90, 30};
      double B_y [] = {89.75, 89.5, 89.25, 89.5};

      enum edge_type edge_type[4] = {GREAT_CIRCLE, GREAT_CIRCLE,
                                     GREAT_CIRCLE, GREAT_CIRCLE};

      A.coordinates_x = A_x;
      A.coordinates_y = A_y;
      A.num_corners = 4;
      A.edge_type = edge_type;
      B.coordinates_x = B_x;
      B.coordinates_y = B_y;
      B.num_corners = 4;
      B.edge_type = edge_type;

      //---------------
      // testing
      //---------------
      if (!new_check_overlap_cells(A,A)) PUT_ERR("error in new_check_overlap_cells(A,A) 3\n")
      if (!new_check_overlap_cells(B,B)) PUT_ERR("error in new_check_overlap_cells(B,B) 3\n")
      if (!new_check_overlap_cells(A,B)) PUT_ERR("error in new_check_overlap_cells(A,B) 3\n")
      if (!new_check_overlap_cells(B,A)) PUT_ERR("error in new_check_overlap_cells(B,A) 3\n")
      if (!check_overlap_cells(A,A)) PUT_ERR("error in check_overlap_cells(A,A) 3\n")
      if (!check_overlap_cells(B,B)) PUT_ERR("error in check_overlap_cells(B,B) 3\n")
      if (!check_overlap_cells(A,B)) PUT_ERR("error in check_overlap_cells(A,B) 3\n")
      if (!check_overlap_cells(B,A)) PUT_ERR("error in check_overlap_cells(B,A) 3\n")
   }

   { // check a cased that failed in an icon-gauss example

      //---------------
      // setup
      //---------------
      struct grid_cell A, B;
      double A_x [] = {-1.7536974358364053e-14, -1.2909868604205013, 1.290986860420493};
      double A_y [] = {29.985135606599414, 28.126432046539517, 28.126432046539499};
      double B_x [] = {0, 1.40625, 1.40625, 0};
      double B_y [] = {29.53125, 29.53125, 30.9375, 30.9375};

      enum edge_type edge_type_a[] = {GREAT_CIRCLE, GREAT_CIRCLE,
                                      GREAT_CIRCLE};
      enum edge_type edge_type_b[] = {LON_CIRCLE, LAT_CIRCLE,
                                      LON_CIRCLE, LAT_CIRCLE};

      A.coordinates_x = A_x;
      A.coordinates_y = A_y;
      A.num_corners = 3;
      A.edge_type = edge_type_a;
      B.coordinates_x = B_x;
      B.coordinates_y = B_y;
      B.num_corners = 4;
      B.edge_type = edge_type_b;

      //---------------
      // testing
      //---------------
      if (!new_check_overlap_cells(A,A)) PUT_ERR("error in new_check_overlap_cells(A,A) 4\n")
      if (!new_check_overlap_cells(B,B)) PUT_ERR("error in new_check_overlap_cells(B,B) 4\n")
      if (!new_check_overlap_cells(A,B)) PUT_ERR("error in new_check_overlap_cells(A,B) 4\n")
      if (!new_check_overlap_cells(B,A)) PUT_ERR("error in new_check_overlap_cells(B,A) 4\n")
      if (!check_overlap_cells(A,A)) PUT_ERR("error in check_overlap_cells(A,A) 4\n")
      if (!check_overlap_cells(B,B)) PUT_ERR("error in check_overlap_cells(B,B) 4\n")
      if (!check_overlap_cells(A,B)) PUT_ERR("error in check_overlap_cells(A,B) 4\n")
      if (!check_overlap_cells(B,A)) PUT_ERR("error in check_overlap_cells(B,A) 4\n")
   }

   { // checks a cyclic problem case
      //---------------
      // setup
      //---------------
      struct grid_cell A, B;
      double A_x [] = {-5, 5, 5, -5};
      double A_y [] = {-5, -5, 5, 5};
      double B_x [] = {350, 10, 10, 350}; // 10, -10, -10, 10
      double B_y [] = {-10, -10, 10, 10};

      enum edge_type edge_type[4] = {GREAT_CIRCLE, GREAT_CIRCLE,
                                     GREAT_CIRCLE, GREAT_CIRCLE};

      A.coordinates_x = A_x;
      A.coordinates_y = A_y;
      A.num_corners = 4;
      A.edge_type = edge_type;
      B.coordinates_x = B_x;
      B.coordinates_y = B_y;
      B.num_corners = 4;
      B.edge_type = edge_type;

      //---------------
      // testing
      //---------------
      if (!new_check_overlap_cells(A,A)) PUT_ERR("error in new_check_overlap_cells(A,A) 5\n")
      if (!new_check_overlap_cells(B,B)) PUT_ERR("error in new_check_overlap_cells(B,B) 5\n")
      if (!new_check_overlap_cells(A,B)) PUT_ERR("error in new_check_overlap_cells(A,B) 5\n")
      if (!new_check_overlap_cells(B,A)) PUT_ERR("error in new_check_overlap_cells(B,A) 5\n")
      if (!check_overlap_cells(A,A)) PUT_ERR("error in check_overlap_cells(A,A) 5\n")
      if (!check_overlap_cells(B,B)) PUT_ERR("error in check_overlap_cells(B,B) 5\n")
      if (!check_overlap_cells(A,B)) PUT_ERR("error in check_overlap_cells(A,B) 5\n")
      if (!check_overlap_cells(B,A)) PUT_ERR("error in check_overlap_cells(B,A) 5\n")
   }

   { // checks a simple problem
      //---------------
      // setup
      //---------------
      struct grid_cell A, B;
      double A_x [] = {0, 1, 1, 0};
      double A_y [] = {0, 0, 1, 1};
      double B_x [] = {0.5, 1.5, 1.5, 0.5};
      double B_y [] = {0.5, 0.5, 1.5, 1.5};

      enum edge_type edge_type[4] = {LAT_CIRCLE, GREAT_CIRCLE,
                                     LAT_CIRCLE, GREAT_CIRCLE};

      A.coordinates_x = A_x;
      A.coordinates_y = A_y;
      A.num_corners = 4;
      A.edge_type = edge_type;
      B.coordinates_x = B_x;
      B.coordinates_y = B_y;
      B.num_corners = 4;
      B.edge_type = edge_type;

      //---------------
      // testing
      //---------------
      if (!new_check_overlap_cells(A,A)) PUT_ERR("error in new_check_overlap_cells(A,A) 6\n")
      if (!new_check_overlap_cells(B,B)) PUT_ERR("error in new_check_overlap_cells(B,B) 6\n")
      if (!new_check_overlap_cells(A,B)) PUT_ERR("error in new_check_overlap_cells(A,B) 6\n")
      if (!new_check_overlap_cells(B,A)) PUT_ERR("error in new_check_overlap_cells(B,A) 6\n")
      if (!check_overlap_cells(A,A)) PUT_ERR("error in check_overlap_cells(A,A) 6\n")
      if (!check_overlap_cells(B,B)) PUT_ERR("error in check_overlap_cells(B,B) 6\n")
      if (!check_overlap_cells(A,B)) PUT_ERR("error in check_overlap_cells(A,B) 6\n")
      if (!check_overlap_cells(B,A)) PUT_ERR("error in check_overlap_cells(B,A) 6\n")
   }

   return TEST_EXIT_CODE;
}