/**
 * 
 */
package xml;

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
	
	@Override
	public String toString() {
		return name;
	}
}
