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
 * TODO: break down this class to set of small, getAttributeName(int index) and getAttributeValue(int index);
 * don't have to be abstract, cause the return just null in many implementations.
 *
 */
public class Interpolation {
	
	public abstract static class AbstractInterpolation {
		
		protected InterpolationMethod method;
		
		protected int nrOfAttributes;
		
		public InterpolationMethod getInterpolationMethod() {
			return method;
		}
		
		public int getNrOfAttributes() {
			return nrOfAttributes;
		}
		
		public abstract String getAttributeName(int index);
		
		public abstract String getAttributeValue(int index);

		/* (non-Javadoc)
		 * @see java.lang.Object#hashCode()
		 */
		@Override
		public int hashCode() {
			final int prime = 31;
			int result = 1;
			result = prime * result
					+ ((method == null) ? 0 : method.hashCode());
			return result;
		}

		/* (non-Javadoc)
		 * @see java.lang.Object#equals(java.lang.Object)
		 */
		@Override
		public boolean equals(Object obj) {
			if (this == obj) {
				return true;
			}
			if (obj == null) {
				return false;
			}
			if (!(obj instanceof AbstractInterpolation)) {
				return false;
			}
			AbstractInterpolation other = (AbstractInterpolation) obj;
			if (method != other.method) {
				return false;
			}
			return true;
		}
	}
	
	public static class Bilinear extends AbstractInterpolation {		
		public Bilinear() {
			nrOfAttributes = 0;
			method = InterpolationMethod.BILINEAR;
		}
		public String getAttributeName(int index) {
			return null;
		}
		public String getAttributeValue(int index) {
			return null;
		}
	}
	
	public static class Bicubic extends AbstractInterpolation {		
		public Bicubic() {
			nrOfAttributes = 0;
			method = InterpolationMethod.BICUBIC;
		}
		public String getAttributeName(int index) {
			return null;
		}
		public String getAttributeValue(int index) {
			return null;
		}
	}
	
	public static class Average extends AbstractInterpolation {
		private boolean partialCoverage;		
		public Average(boolean partialCoverage) {
			nrOfAttributes = 1;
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
	
	public static class NNearestNeighbor extends AbstractInterpolation {
		private int n;
		public NNearestNeighbor(int n) throws IllegalArgumentException {
			if (n < 1) {
				throw new IllegalArgumentException("n must be bigger than 0");
			}
			nrOfAttributes = 1;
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
	
	public static class Conservative extends AbstractInterpolation {
		private boolean enforcedConservation;
		private boolean partialCoverage;
		private Normalisation normalisation;
		
		public Conservative(boolean enforcedConservation, boolean partialCoverage, Normalisation normalisation) {
			nrOfAttributes = 3;
			method = InterpolationMethod.CONSERVATIVE;
			this.enforcedConservation = enforcedConservation;
			this.partialCoverage = partialCoverage;
			this.normalisation = normalisation;
		}
		
		public boolean getEnforcedConservation() {
			return enforcedConservation;
		}
		
		public boolean getPartialCoverage() {
			return partialCoverage;
		}
		
		public Normalisation getNormalisation() {
			return normalisation;
		}
		
		public String getAttributeName(int index) {
			if (index == 0) {
				return Dom.Attribute.ENFORCED_CONSERVATION;
			} else if (index == 1) {
				return Dom.Attribute.PARTIAL_COVERAGE;
			} else if (index == 2) {
				return Dom.Attribute.NORMALISATION;
			}
			return null;
		}
		public String getAttributeValue(int index) {
			if (index == 0) {
				return String.valueOf(enforcedConservation);
			} else if (index == 1) {
				return String.valueOf(partialCoverage);
			} else if (index == 2) {
				return normalisation.toString();
			}
			return null;
		}
	}
	
	public static class IndexBased extends AbstractInterpolation {
		public IndexBased() {
			nrOfAttributes = 0;
			method = InterpolationMethod.INDEX_BASED;
		}
		public String getAttributeName(int index) {
			return null;
		}
		public String getAttributeValue(int index) {
			return null;
		}
	}
	
	public static class PatchRecovery extends AbstractInterpolation {
		private int polynomialOrder;
		private int gaussOrder;
		public PatchRecovery(int polynomialOrder, int gaussOrder) 
				throws IllegalArgumentException {
			if (polynomialOrder < 1) {
				throw new IllegalArgumentException(
						"polynomialOrder must be bigger than 0");
			}
			if (gaussOrder < 1) {
				throw new IllegalArgumentException(
						"gaussOrder must be bigger than 0");
			}
			nrOfAttributes = 2;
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
	
	public static class FixedValue extends AbstractInterpolation {
		private double userValue;
		public FixedValue(double userValue) {
			nrOfAttributes = 1;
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
	
	public static class UserDefined extends AbstractInterpolation {
		public UserDefined() {
			nrOfAttributes = 0;
			method = InterpolationMethod.USER_DEFINED;
		}
		public String getAttributeName(int index) {
			return null;
		}
		public String getAttributeValue(int index) {
			return null;
		}
	}
	
	public static class Check extends AbstractInterpolation {
		public Check() {
			nrOfAttributes = 0;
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
		public static boolean isValidString(String s) {
			return (s.equals(Dom.Value.NONE) || s.equals(Dom.Value.PARTIAL_AVERAGE));
		}
		public static MaskHandling objectFromString(String s) {
			if (s.equals(Dom.Value.PARTIAL_AVERAGE))
				return PARTIAL_AVERAGE;
			// TODO default option (error?)
			return NONE;
		}
		
		@Override
		public String toString() {
			if (this == NONE) return "none";
			// TODO default option (error?)
			return "partial_average";
		}
	}
	
	public enum Normalisation {
		FRACAREA,
		DESTAREA;
		
		public static boolean isValidString(String s) {
			return (s.equals(Dom.Value.FRACAREA) || 
					s.equals(Dom.Value.DESTAREA));
		}
		public static Normalisation objectFromString(String s) {
			if (s.equals(Dom.Value.FRACAREA)) {
				return FRACAREA;
			} else if (s.equals(Dom.Value.DESTAREA)) {
				return DESTAREA;
			}
			return null; 
			//FIXME: find out whether we can return null (Maxim Yastremsky)
		}
		
		@Override
		public String toString() {
			if (this == FRACAREA) return "FRACAREA";
			else if (this == DESTAREA) return "DESTAREA";
			//FIXME: find out whether we can return null (Maxim Yastremsky)
			return null;
		}
	}
}
