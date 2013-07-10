package xml;

import java.util.List;

public class Couple {
	
	/** ID referencing first component */
	private int component1Id;
	
	/** ID referencing second component */
	private int component2Id;
	
	private List<TransientCouple> transientCouples;

	public Couple(int component1Id, int component2Id,
			List<TransientCouple> transientCouples) {
		this.component1Id = component1Id;
		this.component2Id = component2Id;
		this.transientCouples = transientCouples;
	}

	public int getComponent1Id() {
		return component1Id;
	}

	public int getComponent2Id() {
		return component2Id;
	}

	public List<TransientCouple> getTransientCouples() {
		return transientCouples;
	}
	
//	public TransientCouple getTransientCouple(String transientStandardName, )
	
}
