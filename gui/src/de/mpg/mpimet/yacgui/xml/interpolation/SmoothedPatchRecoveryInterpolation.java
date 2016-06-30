package de.mpg.mpimet.yacgui.xml.interpolation;

import de.mpg.mpimet.yacgui.xml.Dom;


/**
 * Definite the class of SmoothedPatchRecoveryInterpolation  
 * 
 * @author Junpei Xu
 * @update Junpei Xu 30/06/2016
 */
public class SmoothedPatchRecoveryInterpolation extends Interpolation {

	private boolean allowSmoothedExtrapolation;
	private int extendSmoothedSourcePatch;
	private int polynomialSmoothedOrder;
	private int gaussSmoothedOrder;
	private boolean allowCornerWeight;
	private float cornerWeight;
	
	public SmoothedPatchRecoveryInterpolation(boolean allowSmoothedExtrapolation, int extendSmoothedSourcePatch,
			int polynomialSmoothedOrder, int gaussSmoothedOrder, boolean allowCornerWeight, float cornerWeight) throws IllegalArgumentException {
		
		if (extendSmoothedSourcePatch < 1) {
			throw new IllegalArgumentException("ExtendSourcePatch must be bigger than 0");
		}
		if (polynomialSmoothedOrder < 1) {
			throw new IllegalArgumentException("PolynomialOrder must be bigger than 0");
		}
		if (gaussSmoothedOrder < 1) {
			throw new IllegalArgumentException("GaussOrder must be bigger than 0");
		}
		if (cornerWeight < 0 || cornerWeight > 1) {
			throw new IllegalArgumentException("GaussOrder must be float between 0 and 1");
		}
		
		attributesNumber = 6;
		method = InterpolationMethod.SMOOTHED_PATCH_RECOVERY;
		this.allowSmoothedExtrapolation = allowSmoothedExtrapolation;
		this.extendSmoothedSourcePatch = extendSmoothedSourcePatch;
		this.polynomialSmoothedOrder = polynomialSmoothedOrder;
		this.gaussSmoothedOrder = gaussSmoothedOrder;
		this.allowCornerWeight = allowCornerWeight;
		this.cornerWeight = cornerWeight;
	}
	
	
	public boolean isAllowExtrapolation() {
		return allowSmoothedExtrapolation;
	}

	public int getExtendSourcePatch() {
		return extendSmoothedSourcePatch;
	}
	
	public int getPolynomialOrder() {
		return polynomialSmoothedOrder;
	}
	
	public int getGaussOrder() {
		return gaussSmoothedOrder;
	}
	
	public boolean isAllowCornerWeight() {
		return allowCornerWeight;
	}

	public float getCornerWeight() {
		return cornerWeight;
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
		} else if (index == 4) {
			return Dom.Attribute.ALLOW_CORNER_WEIGHT;
		} else if (index == 5) {
			return Dom.Attribute.CORNER_WEIGHT;
		}
		return null;
	}
	public String getAttributeValue(int index) {
		if (index == 0) {
			return String.valueOf(allowSmoothedExtrapolation);
		} else if (index == 1) {
			return String.valueOf(extendSmoothedSourcePatch);
		} else if (index == 2) {
			return String.valueOf(polynomialSmoothedOrder);
		} else if (index == 3) {
			return String.valueOf(gaussSmoothedOrder);
		} else if (index == 4) {
			return String.valueOf(allowCornerWeight);
		} else if (index == 5) {
			return String.valueOf(cornerWeight);
		}
		return null;
	}
}
