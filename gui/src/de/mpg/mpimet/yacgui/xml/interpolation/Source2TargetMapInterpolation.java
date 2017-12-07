package de.mpg.mpimet.yacgui.xml.interpolation;

import de.mpg.mpimet.yacgui.xml.Dom;


/**
 * Define interpolation method source to target mapping
 * 
 * @author Junpei Xu junpei.xu@mpimet.mpg.de
 */

public class Source2TargetMapInterpolation extends Interpolation {

	public Source2TargetMapInterpolation() throws IllegalArgumentException {
		attributesNumber = 0;
		method = InterpolationMethod.SOURCE2TARGET_MAP;
	}
}
