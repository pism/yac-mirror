package xml;

import java.util.List;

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
