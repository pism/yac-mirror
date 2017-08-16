package de.mpg.mpimet.yacgui.xml.interpolation;

import de.mpg.mpimet.yacgui.xml.Dom;

/**
 * Definite interpolation method user file
 * 
 * @author Maxim Yastremsky
 */
public class UserFileInterpolation extends Interpolation {
	
	private String filename;
	
	public UserFileInterpolation(String fileName) {
		attributesNumber = 1;
		method = InterpolationMethod.USER_FILE;
		
		this.filename = fileName;
	}

	/**
	 * 
	 * @return file name
	 */
	public String getFilename() {
		return filename;
	}
	
	/**
	 * get attribute name by the order of index
	 * @param index the order of attributes on the panel
	 * @return  the name of attribute
	 * 				if index = 0 return FILENAME
	 */
	public String getAttributeName(int index) {
		if (index == 0) {
			return Dom.Attribute.FILENAME;
		}
		return null;
	}
	
	/**
	 * get attribute value by the order of index
	 * @param index the order of attributes on the panel
	 * @return the value of attribute as String
	 * 				if 0 return filename
	 */
	public String getAttributeValue(int index) {
		if (index == 0) {
			return filename;
		}
		return null;
	}

}
