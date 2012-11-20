/**
 * @file Interpolation.java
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
 * Java representation of &lt;interpolation&gt; xml element as specified in
 * coupling.xsd.
 */
public class Interpolation {
	
	private String method;
	// [0] = "parameterName", [1] = "parameterValue"
	private List<String[]> parameters;
	
	public Interpolation(String method, List<String[]> parameters) {
		this.method = method;
		this.parameters = parameters;
	}
	
	public String getMethod() {
		return method;
	}
	
	public List<String[]> getParameters() {
		return parameters;
	}
	
	public void setMethod(String method) {
		this.method = method;
	}
	
	public void setParameters(List<String[]> parameters) {
		this.parameters = parameters;
	}
	
	@Override
	public String toString() {
		String toString = "[Interpolation method='" + method 
				+ "', parameters='" + parameters + "']";
		return toString;
	}
}
