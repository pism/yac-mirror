package util;

import gui.ComponentPanel;

import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.io.File;

import javax.swing.JFileChooser;
import javax.swing.filechooser.FileFilter;
import javax.swing.filechooser.FileNameExtensionFilter;

public class OpenFileChooser implements ActionListener {
	
	private static final String FILTER_DESCRIPTION = "XML files";
	private static final String FILTER_FILE_EXTENSION = "xml";
	
	private ComponentPanel parentPanel;
	
	public OpenFileChooser(ComponentPanel parent) {
		parentPanel = parent;
	}

	@Override
	public void actionPerformed(ActionEvent event) {
		
		JFileChooser fileChooser = new JFileChooser();
		FileFilter filter = new FileNameExtensionFilter(FILTER_DESCRIPTION, 
				FILTER_FILE_EXTENSION);
		fileChooser.addChoosableFileFilter(filter);
		int status = fileChooser.showOpenDialog(parentPanel);
		if (status == JFileChooser.APPROVE_OPTION) {
			File file = fileChooser.getSelectedFile();
			parentPanel.openXML(file);
		}
		
	}

}
