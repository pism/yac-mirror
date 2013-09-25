package controller;

import gui.CouplingGui;

/**
 * FileStatus tracks the status of a file whether it has been saved or not.
 * 
 * @author teresa
 */
public class FileStatus {
	
	private boolean saved;
	private CouplingGui gui;
	
	/**
	 * FileStatus of a coupling XML file, manipulates given CouplingGui.
	 * 
	 * <p>
	 * FileStatus is initialized with <b><code>saved = true</code></b>.
	 * 
	 * @param gui	GUI to be manipulated
	 */
	public FileStatus(CouplingGui gui) {
		this.gui = gui;
		save();
	}

	public void edit() {
		saved = false;
		gui.setTitleUnsaved();
		gui.enableMenuFileSave();
	}
	
	public void save() {
		saved = true;
		gui.setTitleSaved();
		gui.disableMenuFileSave();
	}
	
	public boolean isSaved() {
		return saved;
	}
}
