package util;

import java.io.File;

import javax.swing.JFileChooser;
import javax.swing.JPanel;
import javax.swing.filechooser.FileFilter;
import javax.swing.filechooser.FileNameExtensionFilter;

public class OpenFileChooser {
	
	private static final String FILTER_DESCRIPTION = "XML files";
	private static final String FILTER_FILE_EXTENSION = "xml";
	
	private JPanel parentPanel;
	
	public OpenFileChooser(JPanel parent) {
		parentPanel = parent;
	}
	
	public File chooseFile() {
		JFileChooser fileChooser = new JFileChooser();
		FileFilter filter = new FileNameExtensionFilter(FILTER_DESCRIPTION, 
				FILTER_FILE_EXTENSION);
		fileChooser.addChoosableFileFilter(filter);
		int status = fileChooser.showOpenDialog(parentPanel);
		File file = null;
		if (status == JFileChooser.APPROVE_OPTION) {
			file = fileChooser.getSelectedFile();
		}
		return file;
	}

}
