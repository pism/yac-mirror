package xml;

/**
 * Class representing &lt;interpolation&gt; element.
 * 
 * <p>
 * Interpolation is an abstract class, the implementations are given as nested 
 * classes.
 * 
 * @author teresa
 *
 */
public abstract class Interpolation {

	private InterpolationMethod method;
	
	private int nrOfAttributes;
	
	protected Interpolation(int nrOfAttributes) throws IllegalAccessException {
		if (nrOfAttributes < 0) {
			throw new IllegalAccessException(
					"nrOfAttributes must be bigger than 0");
		}
		this.nrOfAttributes = nrOfAttributes;
	}
	
	public InterpolationMethod getInterpolationMethod() {
		return method;
	}
	
	public int getNrOfAttributes() {
		return nrOfAttributes;
	}
	
	public abstract String getAttributeName(int index);
	
	public abstract String getAttributeValue(int index);
	
	public class Bilinear extends Interpolation {		
		public Bilinear() throws IllegalAccessException {
			super(0);
			method = InterpolationMethod.BILINEAR;
		}
		public String getAttributeName(int index) {
			return null;
		}
		public String getAttributeValue(int index) {
			return null;
		}
	}
	
	public class Bicubic extends Interpolation {		
		public Bicubic() throws IllegalAccessException {
			super(0);
			method = InterpolationMethod.BICUBIC;
		}
		public String getAttributeName(int index) {
			return null;
		}
		public String getAttributeValue(int index) {
			return null;
		}
	}
	
	public class Average extends Interpolation {
		private MaskHandling maskHandling;		
		public Average(MaskHandling maskHandling) 
				throws IllegalAccessException {
			super(1);
			method = InterpolationMethod.AVERAGE;
			this.maskHandling = maskHandling;
		}
		public MaskHandling getMaskHandling() {
			return maskHandling;
		}
		public String getAttributeName(int index) {
			if (index == 1) {
				return Dom.Attribute.MASK_HANDLING;
			}
			return null;
		}
		public String getAttributeValue(int index) {
			if (index == 1) {
				return maskHandling.toString();
			}
			return null;
		}
	}
	
	public class NNearestNeighbor extends Interpolation {
		private int n;
		public NNearestNeighbor(int n) throws IllegalAccessException {
			super(1);
			if (n < 1) {
				throw new IllegalAccessException("n must be bigger than 0");
			}
			method = InterpolationMethod.N_NEAREST_NEIGHBOR;
			this.n = n;
		}
		public int getN() {
			return n;
		}
		public String getAttributeName(int index) {
			if (index == 1) {
				return Dom.Attribute.N;
			}
			return null;
		}
		public String getAttributeValue(int index) {
			if (index == 1) {
				return String.valueOf(n);
			}
			return null;
		}
	}
	
	public class Conservative extends Interpolation {
		private boolean enforcedConservation;
		private PartialCoverage partialCoverage;
		public Conservative(boolean enforcedConservation, 
				PartialCoverage partialCoverage) throws IllegalAccessException {
			super(2);
			method = InterpolationMethod.CONSERVATIVE;
			this.enforcedConservation = enforcedConservation;
			this.partialCoverage = partialCoverage;
		}
		public boolean getEnforcedConservation() {
			return enforcedConservation;
		}
		public PartialCoverage getPartialCoverage() {
			return partialCoverage;
		}
		public String getAttributeName(int index) {
			if (index == 1) {
				return Dom.Attribute.ENFORCED_CONSERVATION;
			} else if (index == 2) {
				return Dom.Attribute.PARTIAL_COVERAGE;
			}
			return null;
		}
		public String getAttributeValue(int index) {
			if (index == 1) {
				return String.valueOf(enforcedConservation);
			} else if (index == 2) {
				return partialCoverage.toString();
			}
			return null;
		}
	}
	
	public class IndexBased extends Interpolation {
		public IndexBased() throws IllegalAccessException {
			super(0);
			method = InterpolationMethod.INDEX_BASED;
		}
		public String getAttributeName(int index) {
			return null;
		}
		public String getAttributeValue(int index) {
			return null;
		}
	}
	
	public class PatchRecovery extends Interpolation {
		private int polynomialOrder;
		private int gaussOrder;
		public PatchRecovery(int polynomialOrder, int gaussOrder) 
				throws IllegalAccessException {
			super(2);
			if (polynomialOrder < 1) {
				throw new IllegalAccessException(
						"polynomialOrder must be bigger than 0");
			}
			if (gaussOrder < 1) {
				throw new IllegalAccessException(
						"gaussOrder must be bigger than 0");
			}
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
			if (index == 1) {
				return Dom.Attribute.POLYNOMIAL_ORDER;
			} else if (index == 2) {
				return Dom.Attribute.GAUSS_ORDER;
			}
			return null;
		}
		public String getAttributeValue(int index) {
			if (index == 1) {
				return String.valueOf(polynomialOrder);
			} else if (index == 2) {
				return String.valueOf(gaussOrder);
			}
			return null;
		}
	}
	
	public class FixedValue extends Interpolation {
		private double userValue;
		public FixedValue(double userValue) throws IllegalAccessException {
			super(1);
			method = InterpolationMethod.FIXED_VALUE;
			this.userValue = userValue;
		}
		public double getUserValue() {
			return userValue;
		}
		public String getAttributeName(int index) {
			if (index == 1) {
				return Dom.Attribute.USER_VALUE;
			}
			return null;
		}
		public String getAttributeValue(int index) {
			if (index == 1) {
				return String.valueOf(userValue);
			}
			return null;
		}
	}
	
	public class UserDefined extends Interpolation {
		public UserDefined() throws IllegalAccessException {
			super(0);
			method = InterpolationMethod.USER_DEFINED;
		}
		public String getAttributeName(int index) {
			return null;
		}
		public String getAttributeValue(int index) {
			return null;
		}
	}
	
	public class Check extends Interpolation {
		public Check() throws IllegalAccessException {
			super(0);
			method = InterpolationMethod.CHECK;
		}
		public String getAttributeName(int index) {
			return null;
		}
		public String getAttributeValue(int index) {
			return null;
		}
	}
	
	public enum MaskHandling {
		NONE, PARTIAL_AVERAGE;
		@Override
		public String toString() {
			if (this == NONE) return "none";
			return "partial_average";
		}
	}
	
	public enum PartialCoverage {
		A, B, C;
		@Override
		public String toString() {
			if (this == A) return "a";
			else if (this == B) return "b";
			return "c";
		}
	}
}
