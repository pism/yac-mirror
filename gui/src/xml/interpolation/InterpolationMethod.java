/**
 * 
 */
package xml.interpolation;

import java.util.Arrays;
import java.util.Collection;

/**
 * @author teresa
 *
 */
public enum InterpolationMethod {
	
	BILINEAR("bilinear"),
	BICUBIC("bicubic"),
	AVERAGE("average"),
	N_NEAREST_NEIGHBOR("n-nearest_neighbor"),
	CONSERVATIVE("conservative"),
	INDEX_BASED("index_based"),
	PATCH_RECOVERY("patch_recovery"),
	FIXED_VALUE("fixed_value"),
	USER_DEFINED("user_defined"),
	CHECK("check");
	
	private final String name;
	
	private InterpolationMethod(String s) {
		name = s;
	}

	public boolean equalsName(String otherName) {
		return (otherName == null) ? false : name.equals(otherName);
	}
	
	public static boolean isValidName(String name) {
		if (name == null) return false;
		if (BILINEAR.equalsName(name)
				|| BICUBIC.equalsName(name)
				|| AVERAGE.equalsName(name)
				|| N_NEAREST_NEIGHBOR.equalsName(name)
				|| CONSERVATIVE.equalsName(name)
				|| INDEX_BASED.equalsName(name)
				|| PATCH_RECOVERY.equalsName(name)
				|| FIXED_VALUE.equalsName(name)
				|| USER_DEFINED.equalsName(name)
				|| CHECK.equalsName(name))
			return true;
		return false;
	}
	
	public static InterpolationMethod objectFromString(String name) {
		if (name == null) return null;
		if (BILINEAR.equalsName(name)) return BILINEAR;
		else if (BICUBIC.equalsName(name)) return BICUBIC;
		else if (AVERAGE.equalsName(name)) return AVERAGE;
		else if (N_NEAREST_NEIGHBOR.equalsName(name)) return N_NEAREST_NEIGHBOR;
		else if (CONSERVATIVE.equalsName(name)) return CONSERVATIVE;
		else if (INDEX_BASED.equalsName(name)) return INDEX_BASED;
		else if (PATCH_RECOVERY.equalsName(name)) return PATCH_RECOVERY;
		else if (FIXED_VALUE.equalsName(name)) return FIXED_VALUE;
		else if (USER_DEFINED.equalsName(name)) return USER_DEFINED;
		else if (CHECK.equalsName(name)) return CHECK;
		return null;
	}
	
	/**
	 * @return a Collection of all enum String representations, e.g. "bilinear",
	 *         "average" etc.
	 */
	public static Collection<String> asCollection() {
		return Arrays.asList(BILINEAR.name, BICUBIC.name, AVERAGE.name,
				N_NEAREST_NEIGHBOR.name, CONSERVATIVE.name, INDEX_BASED.name,
				PATCH_RECOVERY.name, FIXED_VALUE.name, USER_DEFINED.name,
				CHECK.name);
	}
	
	@Override
	public String toString() {
		return name;
	}
}
