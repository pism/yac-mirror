/**
 * @file TransientCouple.java
 *
 * @copyright Copyright  (C)  2013 Teresa Holfeld <teresa.holfeld@zmaw.de>
 *
 * @version 1.0
 * @author Teresa Holfeld <teresa.holfeld@zmaw.de>
 *
 * This file is part of YAC.
 *
 * YAC is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * YAC is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with YAC.  If not, see <http://www.gnu.org/licenses/>.
 */

package xml;

import java.util.List;


/**
 * Java representation of &lt;transient_couple&gt; xml element as specified in
 * coupling.xsd.
 */
public class TransientCouple {
	
	private int transientID;
	private int source;
	private int target;
	private int couplingPeriod;
	private String couplingPeriodUnit;
	private String couplingOperation;
	private int lag;
	private String lagUnit;
	private int interpolationDoneBy;	// id refs or [1,2] ?
	private List<Interpolation> interpolations;	// TODO enum
	private Double maskValue;
	private String debugOutputDoneBy;
	private boolean debugOutputBeforeInterpolation;
	private boolean enforceWriteRestart;
	
	public TransientCouple(int transientID, int source, int target, 
			int couplingPeriod, String couplingPeriodUnit, 
			String couplingOperation, int lag, String lagUnit, 
			int interpolationDoneBy, List<Interpolation> interpolations, 
			Double maskValue, String debugOutputDoneBy, 
			boolean debugOutputBeforeInterpolation, 
			boolean enforceWriteRestart) {
		this.transientID = transientID;
		this.source = source;
		this.target = target;
		this.couplingPeriod = couplingPeriod;
		this.couplingPeriodUnit = couplingPeriodUnit;
		this.couplingOperation = couplingOperation;
		this.lag = lag;
		this.lagUnit = lagUnit;
		this.interpolationDoneBy = interpolationDoneBy;
		this.interpolations = interpolations;
		this.maskValue = maskValue;
		this.debugOutputDoneBy = debugOutputDoneBy;
		this.debugOutputBeforeInterpolation = 
				debugOutputBeforeInterpolation;
		this.enforceWriteRestart = enforceWriteRestart;
	}
	
	public int getTransientID() {
		return transientID;
	}
	
	public int getSource() {
		return source;
	}
	
	public int getTarget() {
		return target;
	}
	
	public int getCouplingPeriod() {
		return couplingPeriod;
	}
	
	public String getCouplingPeriodUnit() {
		return couplingPeriodUnit;
	}
	
	public String getCouplingOperation() {
		return couplingOperation;
	}
	
	public int getLag() {
		return lag;
	}
	
	public String getLagUnit() {
		return lagUnit;
	}
	
	public int getInterpolationDoneBy() {
		return interpolationDoneBy;
	}
	
	public List<Interpolation> getInterpolations() {
		return interpolations;
	}
	
	public Double getMaskValue() {
		return maskValue;
	}
	
	public String getDebugOutputDoneBy() {
		return debugOutputDoneBy;
	}
	
	public boolean isDebugOutputBeforeInterpolation() {
		return debugOutputBeforeInterpolation;
	}
	
	public boolean isEnforceWriteRestart() {
		return enforceWriteRestart;
	}
	
	public void setTransientID(int transientID) {
		this.transientID = transientID;
	}
	
	public void setSource(int source) {
		this.source = source;
	}
	
	public void setTarget(int target) {
		this.target = target;
	}
	
	public void setCouplingPeriod(int couplingPeriod) {
		this.couplingPeriod = couplingPeriod;
	}
	
	public void setCouplingPeriodUnit(String couplingPeriodUnit) {
		this.couplingPeriodUnit = couplingPeriodUnit;
	}
	
	public void setCouplingOperation(String couplingOperation) {
		this.couplingOperation = couplingOperation;
	}
	
	public void setLag(int lag) {
		this.lag = lag;
	}
	
	public void setLagUnit(String lagUnit) {
		this.lagUnit = lagUnit;
	}
	
	public void setInterpolationDoneBy(int interpolationDoneBy) {
		this.interpolationDoneBy = interpolationDoneBy;
	}
	
	public void setInterpolationMethod(List<Interpolation> interpolations) {
		this.interpolations = interpolations;
	}
	
	public void setMaskValue(Double maskValue) {
		this.maskValue = maskValue;
	}
	
	public void setDebugOutputDoneBy(String debugOutputDoneBy) {
		this.debugOutputDoneBy = debugOutputDoneBy;
	}
	
	public void setDebugOutputBeforeInterpolation(
			boolean debugOutputBeforeInterpolation) {
		this.debugOutputBeforeInterpolation = 
				debugOutputBeforeInterpolation;
	}
	
	public void setEnforceWriteRestart(boolean enforceWriteRestart) {
		this.enforceWriteRestart = enforceWriteRestart;
	}
	
	@Override
	public String toString() {
		String toString = "[TransientCouple \n\t" +
				"transientID='" + transientID + "'\n\t" +
				"source='" + source + "'\n\t" +
				"target='" + target + "'\n\t" +
				"couplingPeriod='" + couplingPeriod + "'\n\t" +
				"couplingPeriodUnit='" + couplingPeriodUnit + "'\n\t" +
				"couplingOperation='" + couplingOperation + "'\n\t" +
				"lag='" + lag + "'\n\t" +
				"lagUnit='" + lagUnit + "'\n\t" +
				"interpolationDoneBy='" + interpolationDoneBy + "'\n\t" +
				"interpolations='" + interpolations + "'\n\t" +
				"maskValue='" + maskValue + "'\n\t" +
				"debugOutputDoneBy='" + debugOutputDoneBy + "'\n\t" +
				"debugOutputBeforeInterpolation='" + debugOutputBeforeInterpolation + "'\n\t" +
				"enforceWriteRestart='" + enforceWriteRestart + "'\n\t]";
		return toString;
	}
}
