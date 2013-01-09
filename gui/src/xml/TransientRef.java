package xml;

public class TransientRef {
	
	private int idRef;
	private int usesGrid;
	
	public TransientRef(int idRef, int usesGrid) {
		this.idRef = idRef;
		this.usesGrid = usesGrid;
	}

	public int getIdRef() {
		return idRef;
	}

	public int getUsesGrid() {
		return usesGrid;
	}

}
