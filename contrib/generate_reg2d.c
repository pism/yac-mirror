#include <math.h>

void generate_reg2d_decomp(int num_points[2], int total_num_procs, int * num_procs) {

  int flag = num_points[0] > num_points[1];
  float ratio = (flag)?((float)(num_points[0]) / (float)(num_points[1])) :
                ((float)(num_points[1]) / (float)(num_points[1]));

  int prev_num_procs[2];
  float curr_proc_ratio, prev_proc_ratio;

  prev_num_procs[!flag] = total_num_procs;
  prev_num_procs[flag] = 1;

  prev_proc_ratio = total_num_procs;
  curr_proc_ratio = total_num_procs;

  for (int i = total_num_procs-1; i > 0; --i) {

    if (total_num_procs%i == 0) {

      curr_proc_ratio = (float)(i) / (float)(total_num_procs/i);

      if (fabs(ratio - curr_proc_ratio) < fabs(ratio - prev_proc_ratio)) {
        prev_num_procs[!flag] = i;
        prev_num_procs[flag] = total_num_procs/i;
        prev_proc_ratio = curr_proc_ratio;
      }
    }
  }

  num_procs[0] = prev_num_procs[0];
  num_procs[1] = prev_num_procs[1];
}
