package util;

/**
 * In a 2-component coupling, a component can be positioned on the left or 
 * right side.
 */
public enum Align {

	LEFT,
	RIGHT;
	
	/**
	 * @return align of the other component
	 */
	public Align getOther() {
		switch (this) {
		case LEFT:
			return RIGHT;
		case RIGHT:
			return LEFT;
		default:
			return null;
		}
	}
	
}
