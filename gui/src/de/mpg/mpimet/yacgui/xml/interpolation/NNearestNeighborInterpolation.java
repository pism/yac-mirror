package de.mpg.mpimet.yacgui.xml.interpolation;

import de.mpg.mpimet.yacgui.xml.Dom;

/**
 * Definite interpolation method n nearest neighbor
 * 
 * @author Maxim Yastremsky
 */
public class NNearestNeighborInterpolation extends Interpolation {
	
	public enum Weighted {
		DISTANCE_WEIGHTED,
		ARITHMETIC_AVERAGE;
		
		public static boolean isValidString(String s) {
			return (s.equals(Dom.Value.DISTANCE_WEIGHTED) || 
					s.equals(Dom.Value.ARITHMETIC_AVERAGE));
		}
		public static Weighted objectFromString(String s) {
			if (s.equals(Dom.Value.DISTANCE_WEIGHTED)) {
				return DISTANCE_WEIGHTED;
			} else if (s.equals(Dom.Value.ARITHMETIC_AVERAGE)) {
				return ARITHMETIC_AVERAGE;
			}
			return null; 
		}
		
		@Override
		public String toString() {
			if (this == DISTANCE_WEIGHTED) {
				return Dom.Value.DISTANCE_WEIGHTED;
			} else if (this == ARITHMETIC_AVERAGE) {
				return Dom.Value.ARITHMETIC_AVERAGE;
			}
			return null;
		}
	}

	private int n;
	private Weighted weighted;
	
	public NNearestNeighborInterpolation(int n, Weighted weighted) throws IllegalArgumentException {
		if (n < 1) {
			throw new IllegalArgumentException("n must be bigger than 0");
		}
		
		attributesNumber = 2;
		method = InterpolationMethod.N_NEAREST_NEIGHBOR;
		this.n = n;
		this.weighted = weighted;
	}
	
	public int getN() {
		return n;
	}
	
	public Weighted getWeighted() {
		return weighted;
	}
	
	public String getAttributeName(int index) {
		if (index == 0) {
			return Dom.Attribute.N;
		} else if (index == 1) {
			return Dom.Attribute.WEIGHTED;
		}
		return null;
	}
	public String getAttributeValue(int index) {
		if (index == 0) {
			return String.valueOf(n);
		} else if (index == 1) {
			return weighted.toString();
		}
		return null;
	}
}
