package xml;

import java.util.List;

import xml.Interpolation.AbstractInterpolation;
import xml.Interpolation.Average;
import xml.Interpolation.Bicubic;
import xml.Interpolation.Bilinear;
import xml.Interpolation.Check;
import xml.Interpolation.Conservative;
import xml.Interpolation.FixedValue;
import xml.Interpolation.IndexBased;
import xml.Interpolation.NNearestNeighbor;
import xml.Interpolation.Normalisation;
import xml.Interpolation.PatchRecovery;
import xml.Interpolation.UserDefined;

public class InterpolationFactory {
	
	
	//TODO: refactor not sufficient methods
	//TODO: why do we throw Errors not Exceptions?
	
	public static AbstractInterpolation createInterpolation(String method, List<String[]> attributes) {
		if (!InterpolationMethod.isValidName(method)) {
			throw new IllegalArgumentException("'" + method + "' is not a valid method");
		}
		InterpolationMethod interpolationMethod = InterpolationMethod.objectFromString(method);
		
		switch (interpolationMethod) {
		case BILINEAR:
			return createBilinear();
		case BICUBIC:
			return createBicubic();
		case AVERAGE:
			return createAverage(attributes);
		case N_NEAREST_NEIGHBOR:
			return createNNearestNeighbor(attributes);
		case CONSERVATIVE:
			return createConservative(attributes);
		case INDEX_BASED:
			return createIndexBased();
		case PATCH_RECOVERY:
			return createPatchRecovery(attributes);
		case FIXED_VALUE:
			return createFixedValue(attributes);
		case USER_DEFINED:
			return createUserDefined();
		case CHECK:
			return createCheck();
		default:
			throw new IllegalArgumentException("'" + method + "' is not a valid method");
		}
	}

	private static Bilinear createBilinear() {
		return new Bilinear();
	}
	
	private static Bicubic createBicubic() {
		return new Bicubic();
	}
	
	private static Average createAverage(List<String[]> attributes) {
		try {
			checkAttributesSize(attributes, 1);
			String[] attribute = attributes.get(0);
			checkAttributeLength(attribute);
			checkAttributeName(attribute, Dom.Attribute.PARTIAL_COVERAGE);
			boolean partialCoverage = Boolean.parseBoolean(attribute[1]);
			
			return new Average(partialCoverage);
		} catch (IllegalArgumentException e) {
			throw new Error(e);
		}
	}
	
	private static NNearestNeighbor createNNearestNeighbor(List<String[]> attributes) {
		try {
			checkAttributesSize(attributes, 1);
			String[] attribute = attributes.get(0);
			checkAttributeLength(attribute);
			checkAttributeName(attribute, Dom.Attribute.N);
			int n = Integer.parseInt(attribute[1]);
			if (n < 1) {
				throw new IllegalArgumentException("n must be bigger than 0");
			}
			return new NNearestNeighbor(n);
		} catch (IllegalArgumentException e) {
			throw new Error(e);
		}
	}
	
	//TODO: Due to the order of element attributes is not specified by XML standard
	// we DO NOT have to assume proper order of attributes in coming list
	// HUGE refactoring of all methods is needed
	
	//FIXME hot fix was made to check them in proper order, fix it later
	private static Conservative createConservative(List<String[]> attributes) {
		try {
			checkAttributesSize(attributes, 3);
			
			String[] attribute1 = attributes.get(0);
			checkAttributeLength(attribute1);
			checkAttributeName(attribute1, Dom.Attribute.ENFORCED_CONSERVATION);
			
			String[] attribute2 = attributes.get(2);
			checkAttributeLength(attribute2);
			checkAttributeName(attribute2, Dom.Attribute.PARTIAL_COVERAGE);
			
			String[] attribute3 = attributes.get(1);
			checkAttributeLength(attribute3);
			checkAttributeName(attribute3, Dom.Attribute.NORMALISATION);
			
			boolean enforcedConservation = Boolean.parseBoolean(attribute1[1]);
			boolean partialCoverage = Boolean.parseBoolean(attribute2[1]);
			
			if (!Normalisation.isValidString(attribute3[1])) {
				throw new IllegalArgumentException("Normalisation String invalid");
			}
			Normalisation normalisation = Normalisation.objectFromString(attribute3[1]);
			return new Conservative(enforcedConservation, partialCoverage, normalisation);
		} catch (IllegalArgumentException e) {
			throw new Error(e);
		}
	}
	
	private static IndexBased createIndexBased() {
		return new IndexBased();
	}
	
	private static PatchRecovery createPatchRecovery(
			List<String[]> attributes) {
		try {
			checkAttributesSize(attributes, 2);
			String[] attribute1 = attributes.get(0);
			checkAttributeLength(attribute1);
			checkAttributeName(attribute1, Dom.Attribute.POLYNOMIAL_ORDER);
			checkPositiveInteger(attribute1[1]);
			String[] attribute2 = attributes.get(1);
			checkAttributeLength(attribute2);
			checkAttributeName(attribute2, Dom.Attribute.GAUSS_ORDER);
			checkPositiveInteger(attribute2[1]);
			int polynomialOrder = Integer.parseInt(attribute1[1]);
			int gaussOrder = Integer.parseInt(attribute2[1]);
			return new PatchRecovery(polynomialOrder, gaussOrder);
		} catch (IllegalArgumentException e) {
			throw new Error(e);
		}
	}
	
	private static FixedValue createFixedValue(List<String[]> attributes) {
		try {
			checkAttributesSize(attributes, 1);
			String[] attribute = attributes.get(0);
			checkAttributeLength(attribute);
			checkAttributeName(attribute, Dom.Attribute.USER_VALUE);
			double userValue = Double.parseDouble(attribute[1]);
			return new FixedValue(userValue);
		} catch (IllegalArgumentException e) {
			throw new Error(e);
		}
	}
	
	private static UserDefined createUserDefined() {
		return new UserDefined();
	}
	
	private static Check createCheck() {
		return new Check();
	}
	
	private static void checkAttributesSize(List<String[]> attributes, int expectation) 
			throws IllegalArgumentException {
		if (attributes.size() != expectation) {
			throw new IllegalArgumentException("attributes must be of size " + expectation);
		}
	}
	
	private static void checkAttributeLength(String[] attribute) throws IllegalArgumentException {
		if (attribute.length != 2) {
			throw new IllegalArgumentException("attribute must be of size 2");
		}
	}
	
	private static void checkAttributeName(String[] attribute, String expectation) {
		if (!attribute[0].equals(expectation)) {
			throw new IllegalArgumentException("attribute[0] must be " + expectation);
		}
	}
	
	private static void checkPositiveInteger(String attribute) {
		int posInt = Integer.parseInt(attribute);
		if (posInt < 1) {
			throw new IllegalArgumentException("attribute must be positive integer");
		}
	}
}
