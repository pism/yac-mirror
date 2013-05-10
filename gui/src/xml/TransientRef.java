package xml;

/**
 * Java representation of &lt;transient_ref&gt; element.
 * 
 * @author Teresa Holfeld, teresa.holfeld@zmaw.de
 */
public class TransientRef {
	
	/** ID of this TransientRef */
	private int id;
	
	/** ID of references Transient */
	private int idRef;
	
	/** ID of references Grid */
	private int usesGrid;
	
	/**
	 * Creates a TransientRef object with id, idRef and usersGrid.
	 * 
	 * @param id		ID of this TransientRef
	 * @param idRef		ID of referenced Transient 
	 * @param usesGrid	ID of referenced Grid
	 */
	public TransientRef(int id, int idRef, int usesGrid) {
		this.id = id;
		this.idRef = idRef;
		this.usesGrid = usesGrid;
	}
	
	/**
	 * @return id: ID of this TransientRef.
	 */
	public int getId() {
		return id;
	}

	/**
	 * @return idRef: ID of referenced Transient.
	 */
	public int getIdRef() {
		return idRef;
	}

	/**
	 * @return usesGrid: ID of referenced Grid.
	 */
	public int getUsesGrid() {
		return usesGrid;
	}

}
