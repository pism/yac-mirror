package de.mpg.mpimet.yacgui.utils;

/**
 * In a 2-component coupling, a component can be positioned on the left or 
 * right side.
 */
public enum Align {
	
	LEFT,
	RIGHT;
	
	/**
	 * @return align of the opposite component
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
	
	/**
	 * @return true if instance is LEFT, false otherwise
	 */
	public boolean isLeft() {
		switch (this) {
		case LEFT:
			return true;
		case RIGHT:
			return false;
		default:
			return false;
		}
	}
	
	/**
	 * @return true if instance is RIGHT, false otherwise
	 */
	public boolean isRight() {
		switch (this) {
		case LEFT:
			return false;
		case RIGHT:
			return true;
		default:
			return false;
		}
	}

	@Override
	public String toString() {
		switch (this) {
		case LEFT:
			return "left";
		case RIGHT:
			return "right";
		default:
			return null;
		}
	}
}
