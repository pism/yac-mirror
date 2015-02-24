package de.mpg.mpimet.yacgui.xml.interpolation;

import de.mpg.mpimet.yacgui.xml.Dom;

public class AverageInterpolation extends Interpolation {

	private boolean partialCoverage;
	
	public AverageInterpolation(boolean partialCoverage) {
		attributesNumber = 1;
		method = InterpolationMethod.AVERAGE;
		this.partialCoverage = partialCoverage;
	}
	
	public boolean getPartialCoverage() {
		return partialCoverage;
	}
	
	public String getAttributeName(int index) {
		if (index == 0) {
			return Dom.Attribute.PARTIAL_COVERAGE;
		}
		return null;
	}
	public String getAttributeValue(int index) {
		if (index == 0) {
			return String.valueOf(partialCoverage);
		}
		return null;
	}
}
