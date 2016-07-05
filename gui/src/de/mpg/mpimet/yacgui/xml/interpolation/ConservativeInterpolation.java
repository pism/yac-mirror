package de.mpg.mpimet.yacgui.xml.interpolation;

import de.mpg.mpimet.yacgui.xml.Dom;

/**
 * Definite interpolation method conservative
 * 
 * @author Maxim Yastremsky
 */
public class ConservativeInterpolation extends Interpolation {
	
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
		}
		
		@Override
		public String toString() {
			if (this == FRACAREA) {
				return Dom.Value.FRACAREA;
			} else if (this == DESTAREA) {
				return Dom.Value.DESTAREA;
			}
			return null;
		}
	}
	
	private boolean enforcedConservation;
	private boolean partialCoverage;
	private Normalisation normalisation;
	
	public ConservativeInterpolation(boolean enforcedConservation, boolean partialCoverage,
			Normalisation normalisation) {
		
		attributesNumber = 3;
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
