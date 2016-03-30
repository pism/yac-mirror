package de.mpg.mpimet.yacgui.ui.dialog.tabpanel;

import java.text.ParseException;

import javax.swing.JFormattedTextField.AbstractFormatter;
import javax.swing.text.DocumentFilter;

public class TimestepFormatter extends AbstractFormatter{
	
	/**
	 * 
	 */
	private static final long serialVersionUID = -3758327977666927872L;

	public Object stringToValue(String text) throws ParseException {			           
        return text;
    }

    public String valueToString(Object value) throws ParseException {
        return (String) value;
    }
	
	public DocumentFilter getDocumentFilter(){
		return new  TimelagInputfilter("[-]+|[-]{1}([0-9]{1}[0-9]*)");
	}

}