#ifndef INTERPLOATION_PLAN_H
#define INTERPLOATION_PLAN_H

struct interpolation_plan_element {

   void (*do_interpolation)(struct interpolation_plan_element ** plan_stack,
                            double ** input_dat, double * output_data);
   void (*free_interpolation_plan_element)(struct interpolation_plan_element * plan);

   void * child_data;
};

void init_interpolation_plan_element_fixed(struct interpolation_plan_element * plan, unsigned num_points,
                                           double fixed_value);

void init_interpolation_plan_element_wpointsum(struct interpolation_plan_element * plan,
                                               unsigned num_interpolated_points,
                                               unsigned * src_indices, //!< two entries per dependency ([block idx][point idx])
                                               unsigned * num_src_per_tgt, double * weights,
                                               unsigned num_remote_points);

/**
 * does an interpolation based on interpolation plans on the stack
 *
 * param[in]  plan_stack  stack containing all interpolation plans to be executed\n
 *                        the last entry has to be NULL
 * param[in]  input_data  field data of the local process\n
 *                        the first entry in input_data contains an array with data that
 *                        was received from other processes as specified by the
 *                        interpolation methods
 * param[out] output_data interpolated points/cells, the order is specified by the
 *                        interpolation method that generated the respective plan
 */
void execute_interpolation_plan_element(struct interpolation_plan_element ** plan_stack,
                                        double ** input_data, double * output_data);

void free_interpolation_plan_element(struct interpolation_plan_element * plan);

#endif // INTERPLOATION_PLAN_H
