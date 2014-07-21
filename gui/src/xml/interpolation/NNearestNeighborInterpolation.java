package xml.interpolation;

import xml.Dom;

public class NNearestNeighborInterpolation extends Interpolation {

	private int n;
	
	public NNearestNeighborInterpolation(int n) throws IllegalArgumentException {
		if (n < 1) {
			throw new IllegalArgumentException("n must be bigger than 0");
		}
		
		attributesNumber = 1;
		method = InterpolationMethod.N_NEAREST_NEIGHBOR;
		this.n = n;
	}
	
	public int getN() {
		return n;
	}
	
	public String getAttributeName(int index) {
		if (index == 0) {
			return Dom.Attribute.N;
		}
		return null;
	}
	public String getAttributeValue(int index) {
		if (index == 0) {
			return String.valueOf(n);
		}
		return null;
	}
}
