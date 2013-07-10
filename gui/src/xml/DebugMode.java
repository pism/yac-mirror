/**
 * 
 */
package xml;

/**
 * Class representing &lt;debug_mode&gt; element.
 * 
 * @author teresa
 */
public class DebugMode {

	private boolean atSourceBeforeInterpolation;
	
	private boolean atSourceAfterInterpolation;
	
	private boolean atTarget;

	/**
	 * @param atSourceBeforeInterpolation
	 * @param atSourceAfterInterpolation
	 * @param atTarget
	 */
	public DebugMode(boolean atSourceBeforeInterpolation,
			boolean atSourceAfterInterpolation, boolean atTarget) {
		this.atSourceBeforeInterpolation = atSourceBeforeInterpolation;
		this.atSourceAfterInterpolation = atSourceAfterInterpolation;
		this.atTarget = atTarget;
	}

	/**
	 * @return the atSourceBeforeInterpolation
	 */
	public boolean isAtSourceBeforeInterpolation() {
		return atSourceBeforeInterpolation;
	}

	/**
	 * @return the atSourceAfterInterpolation
	 */
	public boolean isAtSourceAfterInterpolation() {
		return atSourceAfterInterpolation;
	}

	/**
	 * @return the atTarget
	 */
	public boolean isAtTarget() {
		return atTarget;
	}
	
}
