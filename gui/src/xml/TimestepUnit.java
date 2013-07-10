/**
 * 
 */
package xml;

/**
 * @author teresa
 *
 */
public enum TimestepUnit {

	SECOND("second"),
	MINUTE("minute"),
	HOUR("hour"),
	DAY("day"),
	MONTH("month"),
	YEAR("year"),
	MILLISECOND("millisecond");
	
	private final String name;
	
	private TimestepUnit(String s) {
        name = s;
    }
	
	public boolean equalsName(String otherName) {
		return (otherName == null) ? false : name.equals(otherName);
	}
	
	public static TimestepUnit objectFromString(String name) {
		if (name == null) return null;
		if (SECOND.equals(name)) return SECOND;
		else if (MINUTE.equals(name)) return MINUTE;
		else if (HOUR.equals(name)) return HOUR;
		else if (DAY.equals(name)) return DAY;
		else if (MONTH.equals(name)) return MONTH;
		else if (YEAR.equals(name)) return YEAR;
		else if (MILLISECOND.equals(name)) return MILLISECOND;
		return null;
	}
	
	@Override
	public String toString() {
		return name;
	}
}
