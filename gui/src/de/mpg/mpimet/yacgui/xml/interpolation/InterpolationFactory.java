package de.mpg.mpimet.yacgui.xml.interpolation;

import java.util.List;

import de.mpg.mpimet.yacgui.utils.Logger;
import de.mpg.mpimet.yacgui.xml.Dom;
import de.mpg.mpimet.yacgui.xml.interpolation.ConservativeInterpolation.Normalisation;
import de.mpg.mpimet.yacgui.xml.interpolation.NNearestNeighborInterpolation.Weighted;
import de.mpg.mpimet.yacgui.xml.interpolation.RadialBasisFunctionInterpolation.RBFKernel;

/**
 * Copyright (c) 2013 Max-Planck-Institute for Meteorology, Hamburg.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 *   - Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 *
 *   - Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 *
 *   - Neither the name of Oracle or the names of its
 *     contributors may be used to endorse or promote products derived
 *     from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
 * IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/**
 * Definite the class of InterpolationFactory for loading current interpolations  
 * 
 * @author Maxim Yastremsky
 */

public class InterpolationFactory {
	
	/**
	 * Creates an implementation createInterpolation of {@link Interpolation} according to 
	 * given method, and the attributes respectively
	 * @param method	String representation of {@link InterpolationMethod}
	 * @param attributes  List of parameters with a concrete InterpolationMethod 
	 * @return function return value of a object {@link InterpolationMethod}.
	 */
	public static Interpolation createInterpolation(String method, List<String[]> attributes) {
		if (!InterpolationMethod.isValidName(method)) {
			throw new IllegalArgumentException("'" + method + "' is not a valid method");
		}
		InterpolationMethod interpolationMethod = InterpolationMethod.fromName(method);
		
		switch (interpolationMethod) {
		case AVERAGE:
			return createAverage(attributes);
		case N_NEAREST_NEIGHBOR:
			return createNNearestNeighbor(attributes);
		case RADIAL_BASIS_FUNCTION:
			return createRadialBasisFunction(attributes);
		case CONSERVATIVE:
			return createConservative(attributes);
		case BERNSTEIN_BEZIER:
			return createBernsteinBezier(attributes);
		case PATCH_RECOVERY:
			return createPatchRecovery(attributes);
		case FIXED_VALUE:
			return createFixedValue(attributes);
		case USER_FILE:
			return createUserFile(attributes);
		case SOURCE2TARGET_MAP:
			return createSource2TargetMap(attributes);
		case SMOOTHED_PATCH_RECOVERY:
			return createSmoothedPatchRecovery(attributes);
		default:
			throw new IllegalArgumentException("'" + method + "' is not a valid method");
		}
	}

	/**
	 * Creates an implementation createInterpolation of {@link AverageInterpolation} 
	 * @param attributes  List of parameters of AverageInterpolation: partial coverage, weighted
	 * the order of element attributes follows Alphabetical order
	 * @return a object of {@link AverageInterpolation}.
	 */
	private static AverageInterpolation createAverage(List<String[]> attributes) {
		try {
			checkAttributesSize(attributes, 2);
			
			String[] attribute = attributes.get(0);
			checkAttributeLength(attribute);
			checkAttributeName(attribute, Dom.Attribute.PARTIAL_COVERAGE);
			
			String[] attribute2 = attributes.get(1);
			checkAttributeLength(attribute2);
			checkAttributeName(attribute2, Dom.Attribute.WEIGHTED);
			
			boolean partialCoverage = Boolean.parseBoolean(attribute[1]);
			if (!Weighted.isValidString(attribute2[1])) {
				throw new IllegalArgumentException("Weighted String invalid");
			}
			Weighted weighted = Weighted.objectFromString(attribute2[1]);
			
			return new AverageInterpolation(partialCoverage, weighted);
		} catch (IllegalArgumentException e) {
			Logger.logError(e.getMessage());
			return null;
		}
	}
	
	/**
	 * Creates an implementation createInterpolation of {@link NNearestNeighborInterpolation} 
	 * @param attributes  List of parameters of NNearestNeighborInterpolation: gauss_scale, n, weighted
	 * n is the number of source point values requested for the nearest neighbor interpolation
	 * the order of element attributes follows Alphabetical order
	 * @return a object of {@link NNearestNeighborInterpolation}.
	 */
	private static NNearestNeighborInterpolation createNNearestNeighbor(List<String[]> attributes) {
		try {
			checkAttributesSize(attributes, 3);

			String[] attribute1 = attributes.get(0);
			checkAttributeLength(attribute1);
			checkAttributeName(attribute1, Dom.Attribute.GAUSS_SCALE);
			
			String[] attribute2 = attributes.get(1);
			checkAttributeLength(attribute2);
			checkAttributeName(attribute2, Dom.Attribute.N);
			
			String[] attribute3 = attributes.get(2);
			checkAttributeLength(attribute3);
			checkAttributeName(attribute3, Dom.Attribute.WEIGHTED);
			
			double gaussscalefactor = Double.parseDouble(attribute1[1]);

			int n = Integer.parseInt(attribute2[1]);
			if (n < 1) {
				throw new IllegalArgumentException("n must be bigger than 0");
			}

			if (!Weighted.isValidString(attribute3[1])) {
				throw new IllegalArgumentException("Weighted String invalid");
			}
			Weighted weighted = Weighted.objectFromString(attribute3[1]);
			
			return new NNearestNeighborInterpolation(gaussscalefactor, n, weighted);

		} catch (IllegalArgumentException e) {
			Logger.logError(e.getMessage());
			return null;
		}
	}
	
	/**
	 * Creates an implementation createInterpolation of {@link RadialBasisFunctionInterpolation} 
	 * @param attributes  List of parameters of RadialBasisFunctionInterpolation: n, scale, kernel
	 * n is the number of source point values requested for the radial basis function interpolation
	 * scale is the factor applied to the function
	 * the order of element attributes is alphabetical
	 * @return a object of {@link RadialBasisFunctionInterpolation}.
	 */
	private static RadialBasisFunctionInterpolation createRadialBasisFunction(List<String[]> attributes) {
		try {
			checkAttributesSize(attributes, 3);

			String[] attribute1 = attributes.get(0);
			checkAttributeLength(attribute1);
			checkAttributeName(attribute1, Dom.Attribute.N);

			String[] attribute2 = attributes.get(1);
			checkAttributeLength(attribute2);
			checkAttributeName(attribute2, Dom.Attribute.RBF_KERNEL);

			String[] attribute3 = attributes.get(2);
			checkAttributeLength(attribute3);
			checkAttributeName(attribute3, Dom.Attribute.RBF_SCALE);

			int n = Integer.parseInt(attribute1[1]);
			if (n < 1) {
				throw new IllegalArgumentException("n must be larger than 0");
			}

			if (!RBFKernel.isValidString(attribute2[1])) {
				throw new IllegalArgumentException("RBF Kernel String invalid");
			}
			RBFKernel rbfkernel = RBFKernel.objectFromString(attribute2[1]);

			double rbfscalefactor = Double.parseDouble(attribute3[1]);
			if (rbfscalefactor < 0) {
				throw new IllegalArgumentException("rbf scale factor must be larger than 0");
			}

			return new RadialBasisFunctionInterpolation(n, rbfkernel, rbfscalefactor);

		} catch (IllegalArgumentException e) {
			Logger.logError(e.getMessage());
			return null;
		}
	}
	
	/**
	 * Creates an implementation createInterpolation of {@link ConservativeInterpolation} 
	 * @param attributes  List of parameters of ConservativeInterpolation: enforced conservation, partial coverage, normalisation
 	 * the order of element attributes follows Alphabetical order when they are read from xml 
 	 * meaning attributes[0] &rarr; enforced conservation, attributes[1] &rarr; normalisation, attributes[2] &rarr; partial coverage, attributes[3] &rarr; partial coverage 
	 * @return a object of {@link ConservativeInterpolation}.
	 */
	private static ConservativeInterpolation createConservative(List<String[]> attributes) {
		try {
			checkAttributesSize(attributes, 4);
			
			String[] attribute1 = attributes.get(2);
			checkAttributeLength(attribute1);
			checkAttributeName(attribute1, Dom.Attribute.CONSERVATIVE_ORDER);
			
			String[] attribute2 = attributes.get(0);
			checkAttributeLength(attribute2);
			checkAttributeName(attribute2, Dom.Attribute.ENFORCED_CONSERVATION);
			
			String[] attribute3 = attributes.get(3);
			checkAttributeLength(attribute3);
			checkAttributeName(attribute3, Dom.Attribute.PARTIAL_COVERAGE);
			
			String[] attribute4 = attributes.get(1);
			checkAttributeLength(attribute4);
			checkAttributeName(attribute4, Dom.Attribute.NORMALISATION);

            int conservativeOrder = Integer.parseInt(attribute1[1]);
			boolean enforcedConservation = Boolean.parseBoolean(attribute2[1]);
			boolean partialCoverage = Boolean.parseBoolean(attribute3[1]);
			
			if (!Normalisation.isValidString(attribute4[1])) {
				throw new IllegalArgumentException("Normalisation String invalid");
			}
			Normalisation normalisation = Normalisation.objectFromString(attribute4[1]);
			return new ConservativeInterpolation(conservativeOrder, enforcedConservation, partialCoverage, normalisation);
		} catch (IllegalArgumentException e) {
			Logger.logError(e.getMessage());
			return null;
		}
	}

	/**
	 * Creates an implementation createInterpolation of {@link BernsteinBezierInterpolation} 
	 * @param attributes  List of parameters of BernsteinBezierInterpolation: none
 	 * the order of element attributes follows Alphabetical order when they are read from xml
	 * @return a object of {@link BernsteinBezierInterpolation}.
	 */
	private static BernsteinBezierInterpolation createBernsteinBezier(List<String[]> attributes) {
		try {
			checkAttributesSize(attributes, 0);
			return new BernsteinBezierInterpolation();
		} catch (IllegalArgumentException e) {
			Logger.logError(e.getMessage());
			return null;
		}
	}

	/**
	 * Creates an implementation createInterpolation of {@link PatchRecoveryInterpolation} 
	 * @param attributes  List of parameters of PatchRecoveryInterpolation: allow extrapolation, extend source patch, polynomial order, gauss order
 	 * the order of element attributes follows Alphabetical order when they are read from xml
 	 * meaning attributes[0] &rarr; allow extrapolation, attributes[1] &rarr; extend source patch, attributes[2] &rarr; gauss order, attributes[3] &rarr; polynomial order 
	 * @return a object of {@link PatchRecoveryInterpolation}.
	 */
	private static PatchRecoveryInterpolation createPatchRecovery(List<String[]> attributes) {
		try {
			checkAttributesSize(attributes, 4);
			
			String[] attribute1 = attributes.get(0);
			checkAttributeLength(attribute1);
			checkAttributeName(attribute1, Dom.Attribute.ALLOW_EXTRAPOLATION);
			
			String[] attribute2 = attributes.get(1);
			checkAttributeLength(attribute2);
			checkAttributeName(attribute2, Dom.Attribute.EXTEND_SOURCE_PATCH);
			checkPositiveInteger(attribute2[1]);
			
			String[] attribute3 = attributes.get(3);
			checkAttributeLength(attribute3);
			checkAttributeName(attribute3, Dom.Attribute.POLYNOMIAL_ORDER);
			checkPositiveInteger(attribute3[1]);
			
			String[] attribute4 = attributes.get(2);
			checkAttributeLength(attribute4);
			checkAttributeName(attribute4, Dom.Attribute.GAUSS_ORDER);
			checkPositiveInteger(attribute4[1]);
			
			boolean allowExtrapolation = Boolean.parseBoolean(attribute1[1]);
			int extendSourcePatch = Integer.parseInt(attribute2[1]);
			int polynomialOrder = Integer.parseInt(attribute3[1]);
			int gaussOrder = Integer.parseInt(attribute4[1]);
			
			return new PatchRecoveryInterpolation(allowExtrapolation, extendSourcePatch, polynomialOrder, gaussOrder);
		} catch (IllegalArgumentException e) {
			Logger.logError(e.getMessage());
			return null;
		}
	}
	
	/**
	 * Creates an implementation createInterpolation of {@link FixedValueInterpolation} 
	 * @param attributes  List of parameters of FixedValueInterpolation: user value
	 * @return a object of {@link FixedValueInterpolation}.
	 */
	private static FixedValueInterpolation createFixedValue(List<String[]> attributes) {
		try {
			checkAttributesSize(attributes, 1);
			String[] attribute = attributes.get(0);
			checkAttributeLength(attribute);
			checkAttributeName(attribute, Dom.Attribute.USER_VALUE);
			double userValue = Double.parseDouble(attribute[1]);
			return new FixedValueInterpolation(userValue);
		} catch (IllegalArgumentException e) {
			Logger.logError(e.getMessage());
			return null;
		}
	}
	
	/**
	 * Creates an implementation createInterpolation of {@link UserFileInterpolation} 
	 * @param attributes  List of parameters of UserFileInterpolation: file name
 	 * the order of element attributes follows Alphabetical order when they are read from xml
 	 * meaning attributes[0] &rarr; file name
	 * @return a object of {@link UserFileInterpolation}.
	 */
	private static UserFileInterpolation createUserFile(List<String[]> attributes) {
		try {
			checkAttributesSize(attributes, 1);
			String[] attribute1 = attributes.get(0);
			checkAttributeLength(attribute1);
			checkAttributeName(attribute1, Dom.Attribute.FILENAME);
			String filename = attribute1[1];
			return new UserFileInterpolation(filename);
		} catch (IllegalArgumentException e) {
			Logger.logError(e.getMessage());
			return null;
		}
	}
	
	/**
	 * Creates an implementation createInterpolation of {@link Source2TargetMapInterpolation} 
	 * @param attributes  List of parameters of Source2TargetMapInterpolation: none
 	 * the order of element attributes follows Alphabetical order when they are read from xml
	 * @return a object of {@link Source2TargetMapInterpolation}.
	 */
	private static Source2TargetMapInterpolation createSource2TargetMap(List<String[]> attributes) {
		try {
			checkAttributesSize(attributes, 0);
			return new Source2TargetMapInterpolation();
		} catch (IllegalArgumentException e) {
			Logger.logError(e.getMessage());
			return null;
		}
	}
	
	/**
	 * Creates an implementation createInterpolation of {@link SmoothedPatchRecoveryInterpolation} 
	 * @param attributes  List of parameters of SmoothedPatchRecoveryInterpolation: allow extrapolation, extend source patch, polynomial order, gauss order, allow corner weight, corner weight
 	 * the order of element attributes follows Alphabetical order when they are read from xml
 	 * meaning attributes[0] &rarr; allow corner weight, attributes[1] &rarr; allow extrapolation, attributes[2] &rarr; corner weight,
 	 * attributes[3] &rarr; extend source patch, attributes[4] &rarr; gauss order, attributes[5] &rarr; polynomial order 
	 * @return a object of {@link SmoothedPatchRecoveryInterpolation}.
	 */
	private static SmoothedPatchRecoveryInterpolation createSmoothedPatchRecovery(List<String[]> attributes) {
		try {
			checkAttributesSize(attributes, 6);
			
			String[] attribute1 = attributes.get(1);
			checkAttributeLength(attribute1);
			checkAttributeName(attribute1, Dom.Attribute.ALLOW_EXTRAPOLATION);
			
			String[] attribute2 = attributes.get(3);
			checkAttributeLength(attribute2);
			checkAttributeName(attribute2, Dom.Attribute.EXTEND_SOURCE_PATCH);
			checkPositiveInteger(attribute2[1]);
			
			String[] attribute3 = attributes.get(5);
			checkAttributeLength(attribute3);
			checkAttributeName(attribute3, Dom.Attribute.POLYNOMIAL_ORDER);
			checkPositiveInteger(attribute3[1]);
			
			String[] attribute4 = attributes.get(4);
			checkAttributeLength(attribute4);
			checkAttributeName(attribute4, Dom.Attribute.GAUSS_ORDER);
			checkPositiveInteger(attribute4[1]);
			
			String[] attribute5 = attributes.get(0);
			checkAttributeLength(attribute5);
			checkAttributeName(attribute5, Dom.Attribute.ALLOW_CORNER_WEIGHT);
			
			String[] attribute6 = attributes.get(2);
			checkAttributeLength(attribute6);
			checkAttributeName(attribute6, Dom.Attribute.CORNER_WEIGHT);
			float upperBound = 1;
			float lowerBound = 0;
			checkFloatBound(Dom.Attribute.CORNER_WEIGHT,attribute6[1],upperBound,lowerBound);
			
			boolean allowSmoothedExtrapolation = Boolean.parseBoolean(attribute1[1]);
			int extendSmoothedSourcePatch = Integer.parseInt(attribute2[1]);
			int polynomialSmoothedOrder = Integer.parseInt(attribute3[1]);
			int gaussSmoothedOrder = Integer.parseInt(attribute4[1]);
			boolean allowCornerWeight = Boolean.parseBoolean(attribute5[1]);
			float cornerWeight = Float.parseFloat(attribute6[1]);
			
			return new SmoothedPatchRecoveryInterpolation(allowSmoothedExtrapolation, extendSmoothedSourcePatch, polynomialSmoothedOrder, gaussSmoothedOrder,allowCornerWeight,cornerWeight);
		} catch (IllegalArgumentException e) {
			Logger.logError(e.getMessage());
			return null;
		}
	}
	
	/**
	 * dealt with the exception of attributes size overflow
	 * @param attributes  List of parameters of a InterpolationMethod
	 * @param expectation  the number of parameters that the InterpolationMethod requires
	 * @throws IllegalArgumentException attributes must be of expected size
	 */
	private static void checkAttributesSize(List<String[]> attributes, int expectation) 
			throws IllegalArgumentException {
		if (attributes.size() != expectation) {
			throw new IllegalArgumentException("attributes must be of size " + expectation);
		}
	}
	
	/**
	 * dealt with exception of the element of attributes size overflow, supposed to be 2
	 * @param attribute   one parameter from attributes list including attribute[0] for the name and attribute[1] for the value  
	 * @throws IllegalArgumentException attribute must be of size 2
	 */
	private static void checkAttributeLength(String[] attribute) throws IllegalArgumentException {
		if (attribute.length != 2) {
			throw new IllegalArgumentException("attribute must be of size 2");
		}
	}
	
	/**
	 * dealt with exception of attributes disorder
	 * @param attribute   one parameter from attributes list, here only check the name attribute[0] equals to expectation 
	 * @param expectation  the name of parameters that the attribute should be
	 * @throws IllegalArgumentException attribute[0] must beof expected size.
	 */
	private static void checkAttributeName(String[] attribute, String expectation) {
		if (!attribute[0].equals(expectation)) {
			throw new IllegalArgumentException("attribute[0] must be " + expectation);
		}
	}
	
	/**
	 * dealt with exception of negative integer 
	 * @param attribute   the value of one parameter from attributes list, attribute[1]
	 * @throws IllegalArgumentException attribute must be positive integer
	 */
	private static void checkPositiveInteger(String attribute) {
		int posInt = Integer.parseInt(attribute);
		if (posInt < 1) {
			throw new IllegalArgumentException("attribute must be positive integer");
		}
	}
	
	/**
	 * check if a float value locals within a given bound
	 * @param name        the parameter of a float value to be check 
	 * @param attribute   the value of one parameter from attributes list, attribute[1]
	 * @param upperBound  the maximum value 
	 * @param lowerBound  the minimum value
	 * @throws IllegalArgumentException "name + " must be float between 0 and 1."
	 */
	private static void checkFloatBound(String name, String attribute, float upperBound, float lowerBound) {
		float posFloat = Float.parseFloat(attribute);
		if (posFloat < lowerBound || posFloat > upperBound) {
			throw new IllegalArgumentException( name + " must be float between 0 and 1");
		}
	}
}
