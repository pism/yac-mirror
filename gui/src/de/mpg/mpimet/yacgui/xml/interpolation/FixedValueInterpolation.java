package de.mpg.mpimet.yacgui.xml.interpolation;

import de.mpg.mpimet.yacgui.xml.Dom;

/**
 * Definite interpolation method fixed value
 * 
 * @author Maxim Yastremsky
 */
public class FixedValueInterpolation extends Interpolation {
	
	private double userValue;
	
	public FixedValueInterpolation(double userValue) {
		attributesNumber = 1;
		method = InterpolationMethod.FIXED_VALUE;
		this.userValue = userValue;
	}
	public double getUserValue() {
		return userValue;
	}
	public String getAttributeName(int index) {
		if (index == 0) {
			return Dom.Attribute.USER_VALUE;
		}
		return null;
	}
	public String getAttributeValue(int index) {
		if (index == 0) {
			return String.valueOf(userValue);
		}
		return null;
	}

}
