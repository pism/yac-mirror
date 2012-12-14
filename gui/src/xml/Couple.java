/**
 * @file Couple.java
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

import java.util.ArrayList;
import java.util.List;


/**
 * Java representation of &lt;couple&gt; xml element as specified in
 * coupling.xsd.
 *
 */
public class Couple {
	
	private int component1;
	private int component2;
	private List<TransientCouple> transientCouples;
	
	public Couple(int component1, int component2,
			List<TransientCouple> transientCouples) {
		this.component1 = component1;
		this.component2 = component2;
		this.transientCouples = transientCouples;
	}
	
	/**
	 * Constructor creates Couple with empty list of TransientCouples.<br>
	 * If list of transientCouples stays empty, this object will not conform to 
	 * the &lt;couple&gt; element as specified in coupling.xsd.
	 * 
	 * @param component1 ID of &lt;component1&gt;
	 * @param component2 ID of &lt;component2&gt;
	 */
	public Couple(int component1, int component2) {
		this.component1 = component1;
		this.component2 = component2;
		this.transientCouples = new ArrayList<TransientCouple>();
	}
	
	public int getComponent1() {
		return component1;
	}
	
	public int getComponent2() {
		return component2;
	}
	
	public List<TransientCouple> getTransientCouples() {
		return transientCouples;
	}
	
	public void setComponent1(int component1) {
		this.component1 = component1;
	}
	
	public void setComponent2(int component2) {
		this.component2 = component2;
	}
	
	public void setTransientCouples(List<TransientCouple> transientCouples) {
		this.transientCouples = transientCouples;
	}
	
	@Override
	public String toString() {
		StringBuilder builder = new StringBuilder();
		builder.append("[Couple\n");
		builder.append("component1='");
		builder.append(component1);
		builder.append("'\n");
		builder.append("component2='");
		builder.append(component2);
		builder.append("'\n");
		builder.append("transientCouples=");
		for (TransientCouple transientCouple : transientCouples) {
			builder.append(transientCouple.toString());
			builder.append("\n");
		}
		builder.append("]");
		return builder.toString();
	}
}
