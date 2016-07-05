package de.mpg.mpimet.yacgui.xml.interpolation;

import de.mpg.mpimet.yacgui.xml.Dom;
import de.mpg.mpimet.yacgui.xml.interpolation.NNearestNeighborInterpolation.Weighted;

/**
 * Definite interpolation method average
 * 
 * @author Maxim Yastremsky
 */
public class AverageInterpolation extends Interpolation {

	private boolean partialCoverage;
	private Weighted weighted;
	
	public AverageInterpolation(boolean partialCoverage, Weighted weighted) {
		attributesNumber = 2;
		method = InterpolationMethod.AVERAGE;
		this.partialCoverage = partialCoverage;
		this.weighted = weighted;
	}
	
	public boolean getPartialCoverage() {
		return partialCoverage;
	}
	
	public Weighted getWeighted() {
		return weighted;
	}
	
	public String getAttributeName(int index) {
		if (index == 0) {
			return Dom.Attribute.PARTIAL_COVERAGE;
		} else if (index == 1) {
			return Dom.Attribute.WEIGHTED;
		}
		return null;
	}
	public String getAttributeValue(int index) {
		if (index == 0) {
			return String.valueOf(partialCoverage);
		} else if (index == 1) {
			return weighted.toString();
		}
		return null;
	}
}
