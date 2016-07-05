package de.mpg.mpimet.yacgui.xml.interpolation;

import de.mpg.mpimet.yacgui.xml.Dom;

/**
 * Definite interpolation method patch recovery
 * 
 * @author Maxim Yastremsky
 */
public class PatchRecoveryInterpolation extends Interpolation {

	private boolean allowExtrapolation;
	private int extendSourcePatch;
	private int polynomialOrder;
	private int gaussOrder;
	
	public PatchRecoveryInterpolation(boolean allowExtrapolation, int extendSourcePatch,
			int polynomialOrder, int gaussOrder) throws IllegalArgumentException {
		
		if (extendSourcePatch < 1) {
			throw new IllegalArgumentException("ExtendSourcePatch must be bigger than 0");
		}
		if (polynomialOrder < 1) {
			throw new IllegalArgumentException("PolynomialOrder must be bigger than 0");
		}
		if (gaussOrder < 1) {
			throw new IllegalArgumentException("GaussOrder must be bigger than 0");
		}
		
		attributesNumber = 4;
		method = InterpolationMethod.PATCH_RECOVERY;
		this.allowExtrapolation = allowExtrapolation;
		this.extendSourcePatch = extendSourcePatch;
		this.polynomialOrder = polynomialOrder;
		this.gaussOrder = gaussOrder;
	}
	
	public boolean isAllowExtrapolation() {
		return allowExtrapolation;
	}

	public int getExtendSourcePatch() {
		return extendSourcePatch;
	}
	
	public int getPolynomialOrder() {
		return polynomialOrder;
	}
	
	public int getGaussOrder() {
		return gaussOrder;
	}
	
	public String getAttributeName(int index) {
		if (index == 0) {
			return Dom.Attribute.ALLOW_EXTRAPOLATION;
		} else if (index == 1) {
			return Dom.Attribute.EXTEND_SOURCE_PATCH;
		} else if (index == 2) {
			return Dom.Attribute.POLYNOMIAL_ORDER;
		} else if (index == 3) {
			return Dom.Attribute.GAUSS_ORDER;
		}
		return null;
	}
	public String getAttributeValue(int index) {
		if (index == 0) {
			return String.valueOf(allowExtrapolation);
		} else if (index == 1) {
			return String.valueOf(extendSourcePatch);
		} else if (index == 2) {
			return String.valueOf(polynomialOrder);
		} else if (index == 3) {
			return String.valueOf(gaussOrder);
		}
		return null;
	}
}
