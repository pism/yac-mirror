package xml.interpolation;

import xml.Dom;

public class PatchRecoveryInterpolation extends Interpolation {

	private int polynomialOrder;
	private int gaussOrder;
	
	public PatchRecoveryInterpolation(int polynomialOrder, int gaussOrder) 
			throws IllegalArgumentException {
		
		if (polynomialOrder < 1) {
			throw new IllegalArgumentException("PolynomialOrder must be bigger than 0");
		}
		if (gaussOrder < 1) {
			throw new IllegalArgumentException("GaussOrder must be bigger than 0");
		}
		
		attributesNumber = 2;
		method = InterpolationMethod.PATCH_RECOVERY;
		this.polynomialOrder = polynomialOrder;
		this.gaussOrder = gaussOrder;
	}
	
	public int getPolynomialOrder() {
		return polynomialOrder;
	}
	
	public int getGaussOrder() {
		return gaussOrder;
	}
	
	public String getAttributeName(int index) {
		if (index == 0) {
			return Dom.Attribute.POLYNOMIAL_ORDER;
		} else if (index == 1) {
			return Dom.Attribute.GAUSS_ORDER;
		}
		return null;
	}
	public String getAttributeValue(int index) {
		if (index == 0) {
			return String.valueOf(polynomialOrder);
		} else if (index == 1) {
			return String.valueOf(gaussOrder);
		}
		return null;
	}
}
