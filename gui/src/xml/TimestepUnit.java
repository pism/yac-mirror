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
	
	@Override
	public String toString() {
		return name;
	}
}
