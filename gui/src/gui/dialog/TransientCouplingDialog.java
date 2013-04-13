package gui.dialog;

import java.awt.BorderLayout;
import java.awt.Component;
import java.awt.FlowLayout;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;

import javax.swing.BoxLayout;
import javax.swing.ButtonGroup;
import javax.swing.JButton;
import javax.swing.JCheckBox;
import javax.swing.JComboBox;
import javax.swing.JDialog;
import javax.swing.JFormattedTextField;
import javax.swing.JLabel;
import javax.swing.JOptionPane;
import javax.swing.JPanel;
import javax.swing.JRadioButton;
import javax.swing.JTabbedPane;
import javax.swing.JTextField;
import javax.swing.border.EmptyBorder;

/**
 * TODO: event handler for button clicks
 * 
 * @author teresa
 * 
 */
@Deprecated
public class TransientCouplingDialog extends JDialog {

	private static final long serialVersionUID = 4524241296615105726L;

	private static final String TITLE_INTERPOLATION = "Interpolation";
	private static final String TITLE_TIMESTEP = "Timestep";
	private static final String TITLE_MORE = "More";

	private static final String[] interpolations = { "none selected",
			"bilinear", "bicubic", "average", "nearest_neighbor",
			"n-nearest_neighbor", "conservative", "no_value", "fixed_value",
			"user_defined", "index_based" };
	private static final String[] operations = { "accumulate", "average",
			"none" };

	private String transientStandardName;
	private String grids;

	private enum Tab {
		INTERPOLATION, TIMESTEP, MORE
	}

	public TransientCouplingDialog(String transientStandardName, String grid1,
			String grid2) {
		super();
		this.transientStandardName = transientStandardName;
		grids = grid1 + " --> " + grid2;

		JPanel optionPane1 = createInterpolationTabPanel();
		JPanel optionPane2 = createTimestepTabPanel();
		JPanel optionPane3 = createMoreTabPanel();
		
//		optionPane1.add

		setTitle("Coupling " + transientStandardName);

		JTabbedPane tabbedPane = new JTabbedPane();
		tabbedPane.addTab("Interpolation", optionPane1);
		tabbedPane.addTab("Timestep", optionPane2);
		tabbedPane.addTab("More", optionPane3);
		setContentPane(tabbedPane);
	}

	// Interpolation panel

	private JPanel createInterpolationTabPanel() {
		JPanel panel = new JPanel();
		panel.setLayout(new BorderLayout(5, 5));

		// top: headline
		JPanel top = createHeadlinePanel(TITLE_INTERPOLATION);

		// center
		JPanel center = createCenterPanel();

		// center: interpolation methods
		JPanel interpolationMethods = createInterpolationMethodOptionsPanel();
		center.add(interpolationMethods);

		// bottom
		JPanel bottom = createBottomPanel(Tab.INTERPOLATION);

		panel.add(top, BorderLayout.PAGE_START);
		panel.add(center, BorderLayout.CENTER);
		panel.add(bottom, BorderLayout.PAGE_END);
		return panel;
	}

	@Deprecated
	private static JPanel createInterpolationDoneByPanel() {
		// the panel and its layout
		JPanel interpolationDoneByPanel = new JPanel();
		interpolationDoneByPanel.setLayout(new BoxLayout(
				interpolationDoneByPanel, BoxLayout.PAGE_AXIS));
		// interpolationDoneByPanel.setBorder(BorderFactory
		// .createLineBorder(Color.LIGHT_GRAY));

		// label text
		JLabel doneByLabel = new JLabel("Interpolation done by \n");
		doneByLabel.setAlignmentX(Component.CENTER_ALIGNMENT);
		doneByLabel.setBorder(new EmptyBorder(5, 5, 5, 5));

		// radio buttons
		JPanel radioButtons = new JPanel();
		radioButtons.setLayout(new FlowLayout());
		JRadioButton sourceButton = new JRadioButton("source");
		JRadioButton targetButton = new JRadioButton("target");
		ButtonGroup group = new ButtonGroup();
		group.add(sourceButton);
		group.add(targetButton);
		radioButtons.add(sourceButton);
		radioButtons.add(targetButton);

		// add elements to panel
		interpolationDoneByPanel.add(doneByLabel);
		interpolationDoneByPanel.add(radioButtons);
		return interpolationDoneByPanel;
	}

	private static JPanel createInterpolationMethodOptionsPanel() {
		// the panel and its layout
		JPanel interpolationMethods = new JPanel();
		interpolationMethods.setLayout(new BoxLayout(interpolationMethods,
				BoxLayout.PAGE_AXIS));

		// label
		JLabel chooseLabel = new JLabel(
				"Choose preferred interpolation method.");
		chooseLabel.setAlignmentX(Component.CENTER_ALIGNMENT);
		chooseLabel.setBorder(new EmptyBorder(5, 5, 0, 5));
		interpolationMethods.add(chooseLabel);

		// option 1
		JPanel option1 = new JPanel();
		JLabel option1Label = new JLabel("Option 1: ");
		option1.add(option1Label);
		JComboBox<String> interpolationList1 = new JComboBox<String>(
				interpolations);
		interpolationList1.setSelectedIndex(0);
		interpolationList1.setBorder(new EmptyBorder(5, 5, 5, 5));
		option1.add(interpolationList1);

		// option 2
		JPanel option2 = new JPanel();
		JLabel option2Label = new JLabel("Option 2: ");
		option2.add(option2Label);
		JComboBox<String> interpolationList2 = new JComboBox<String>(
				interpolations);
		interpolationList2.setSelectedIndex(0);
		interpolationList2.setBorder(new EmptyBorder(5, 5, 5, 5));
		option2.add(interpolationList2);

		// option 3
		JPanel option3 = new JPanel();
		JLabel option3Label = new JLabel("Option 3: ");
		option3.add(option3Label);
		JComboBox<String> interpolationList3 = new JComboBox<String>(
				interpolations);
		interpolationList3.setSelectedIndex(0);
		interpolationList3.setBorder(new EmptyBorder(5, 5, 5, 5));
		option3.add(interpolationList3);

		// button for adding more options
		JButton newButton = new JButton("Add more interpolations");
		newButton.setAlignmentX(Component.CENTER_ALIGNMENT);

		// add elements to panel
		interpolationMethods.add(option1);
		interpolationMethods.add(option2);
		interpolationMethods.add(option3);
		interpolationMethods.add(newButton);
		return interpolationMethods;
	}

	// Timestep panel

	private JPanel createTimestepTabPanel() {
		JPanel panel = new JPanel();
		panel.setLayout(new BorderLayout(5, 5));

		// top: headline
		JPanel top = createHeadlinePanel(TITLE_TIMESTEP);

		// center
		JPanel center = createCenterPanel();
		JPanel timestepOptionsPanel = createTimestepOptionsPanel();
		center.add(timestepOptionsPanel);

		// bottom
		JPanel bottom = createBottomPanel(Tab.TIMESTEP);

		panel.add(top, BorderLayout.PAGE_START);
		panel.add(center, BorderLayout.CENTER);
		panel.add(bottom, BorderLayout.PAGE_END);
		return panel;
	}

	private static JPanel createTimestepOptionsPanel() {
		// the panel and its layout
		JPanel optionsPanel = new JPanel();
		optionsPanel
				.setLayout(new BoxLayout(optionsPanel, BoxLayout.PAGE_AXIS));

		// source timestep
		JPanel sourceTimestep = new JPanel();
		JLabel sourceTimestepLabel = new JLabel("Source timestep: ");
		sourceTimestep.add(sourceTimestepLabel);
		JFormattedTextField sourceTimestepInputField = new JFormattedTextField();
		sourceTimestepInputField.setColumns(10);
		sourceTimestepInputField.setValue(new Integer(10));
		sourceTimestepInputField.setHorizontalAlignment(JTextField.RIGHT);
		sourceTimestep.add(sourceTimestepInputField);
		JLabel sourceUnitLabel = new JLabel("nbr_sec");
		sourceTimestep.add(sourceUnitLabel);

		// target timestep
		JPanel targetTimestep = new JPanel();
		JLabel targetTimestepLabel = new JLabel("Target timestep: ");
		targetTimestep.add(targetTimestepLabel);
		JFormattedTextField targetTimestepInputField = new JFormattedTextField();
		targetTimestepInputField.setColumns(10);
		targetTimestepInputField.setValue(new Integer(20));
		targetTimestepInputField.setHorizontalAlignment(JTextField.RIGHT);
		targetTimestep.add(targetTimestepInputField);
		JLabel targetUnitLabel = new JLabel("nbr_sec");
		targetTimestep.add(targetUnitLabel);

		// coupling period
		JPanel couplingPeriod = new JPanel();
		JLabel couplingPeriodLabel = new JLabel("Coupling period: ");
		couplingPeriod.add(couplingPeriodLabel);
		JFormattedTextField couplingPeriodInputField = new JFormattedTextField();
		couplingPeriodInputField.setColumns(10);
		couplingPeriodInputField.setValue(new Integer(60));
		couplingPeriodInputField.setHorizontalAlignment(JTextField.RIGHT);
		couplingPeriod.add(couplingPeriodInputField);
		JLabel couplingPeriodUnitLabel = new JLabel("nbr_sec");
		couplingPeriod.add(couplingPeriodUnitLabel);

		// operation
		JPanel operation = new JPanel();
		JLabel operationLabel = new JLabel("Operation: ");
		operation.add(operationLabel);
		JComboBox<String> operationList = new JComboBox<String>(operations);
		operationList.setSelectedIndex(0);
		operationList.setBorder(new EmptyBorder(5, 5, 5, 5));
		operation.add(operationList);

		// lag
		JPanel lag = new JPanel();
		JLabel lagLabel = new JLabel("Lag: ");
		lag.add(lagLabel);
		JFormattedTextField lagInputField = new JFormattedTextField();
		lagInputField.setColumns(10);
		lagInputField.setValue(new Integer(60));
		lagInputField.setHorizontalAlignment(JTextField.RIGHT);
		lag.add(lagInputField);
		JLabel lagUnitLabel = new JLabel("nbr_sec");
		lag.add(lagUnitLabel);

		optionsPanel.add(sourceTimestep);
		optionsPanel.add(targetTimestep);
		optionsPanel.add(couplingPeriod);
		optionsPanel.add(operation);
		optionsPanel.add(lag);
		return optionsPanel;
	}

	// More panel

	private JPanel createMoreTabPanel() {
		JPanel panel = new JPanel();
		panel.setLayout(new BorderLayout(5, 5));

		// top: headline
		JPanel top = createHeadlinePanel(TITLE_MORE);

		// center
		JPanel center = createCenterPanel();
		JPanel timestepOptionsPanel = createMoreOptionsPanel();
		center.add(timestepOptionsPanel);

		// bottom
		JPanel bottom = createBottomPanel(Tab.MORE);

		panel.add(top, BorderLayout.PAGE_START);
		panel.add(center, BorderLayout.CENTER);
		panel.add(bottom, BorderLayout.PAGE_END);
		return panel;
	}

	private static JPanel createMoreOptionsPanel() {
		JPanel moreOptionsPanel = new JPanel();
		moreOptionsPanel.setLayout(new BoxLayout(moreOptionsPanel,
				BoxLayout.PAGE_AXIS));

		JPanel maskPanel = new JPanel();
		JLabel maskLabel = new JLabel("Mask value: ");
		maskPanel.add(maskLabel);
		JFormattedTextField maskValue = new JFormattedTextField();
		maskValue.setColumns(10);
		maskValue.setValue(new Double(999.0));
		maskValue.setHorizontalAlignment(JTextField.RIGHT);
		maskPanel.add(maskValue);

		JPanel debugModePanel = new JPanel();
		debugModePanel.setLayout(new BoxLayout(debugModePanel,
				BoxLayout.PAGE_AXIS));
		JLabel debugModeLabel = new JLabel("Debug mode: ");
		debugModeLabel.setAlignmentX(Component.CENTER_ALIGNMENT);
		debugModeLabel.setBorder(new EmptyBorder(5, 5, 5, 5));
		debugModePanel.add(debugModeLabel);
		JLabel doneByLabel = new JLabel("Output done by ");
		doneByLabel.setAlignmentX(Component.CENTER_ALIGNMENT);
		debugModePanel.add(doneByLabel);
		// radio buttons
		JPanel radioButtons = new JPanel();
		radioButtons.setLayout(new FlowLayout());
		JRadioButton sourceButton = new JRadioButton("source");
		JRadioButton targetButton = new JRadioButton("target");
		ButtonGroup group = new ButtonGroup();
		group.add(sourceButton);
		group.add(targetButton);
		radioButtons.add(sourceButton);
		radioButtons.add(targetButton);
		debugModePanel.add(radioButtons);

		// before interpolation checkbox
		JPanel beforeInterpolationPanel = new JPanel();
		JCheckBox beforeInterpolationCheckBox = new JCheckBox(
				" before interpolation");
		beforeInterpolationPanel.add(beforeInterpolationCheckBox);

		// enforce write-restart
		JPanel enforceWriteRestartPanel = new JPanel();
		JCheckBox enforceWriteRestartCheckBox = new JCheckBox(
				" enforce write-restart");
		enforceWriteRestartPanel.add(enforceWriteRestartCheckBox);

		moreOptionsPanel.add(maskPanel);
		moreOptionsPanel.add(debugModePanel);
		moreOptionsPanel.add(beforeInterpolationPanel);
		moreOptionsPanel.add(enforceWriteRestartPanel);
		return moreOptionsPanel;
	}

	// re-used JPanel creation methods

	private JPanel createHeadlinePanel(String title) {
		JPanel headlinePanel = new JPanel();
		headlinePanel.setLayout(new BoxLayout(headlinePanel,
				BoxLayout.PAGE_AXIS));
		headlinePanel.setBorder(new EmptyBorder(5, 5, 5, 5));
		JLabel label = new JLabel(title + " for transient \n'"
				+ transientStandardName + "'");
		JLabel gridsLabel = new JLabel("with grids " + grids);
		headlinePanel.add(label);
		headlinePanel.add(gridsLabel);
		return headlinePanel;
	}

	private static JPanel createCenterPanel() {
		JPanel centerPanel = new JPanel();
		centerPanel.setLayout(new BoxLayout(centerPanel, BoxLayout.PAGE_AXIS));
		centerPanel.setBorder(new EmptyBorder(5, 5, 5, 5));
		return centerPanel;
	}

	private JPanel createBottomPanel(Tab tab) {
		JPanel bottom = new JPanel();
		final JButton button = new JButton("Save");

		switch (tab) {
		case INTERPOLATION:
			button.addActionListener(new ActionListener() {
				public void actionPerformed(ActionEvent event) {
					saveButtonTabInterpolationActionPerformed(event, button);
				}
			});
			break;
		case TIMESTEP:
			button.addActionListener(new ActionListener() {
				public void actionPerformed(ActionEvent event) {
					saveButtonTabTimestepActionPerformed(event, button);
				}
			});
			break;
		case MORE:
			button.addActionListener(new ActionListener() {
				public void actionPerformed(ActionEvent event) {
					saveButtonTabMoreActionPerformed(event, button);
				}
			});
			break;
		}

		bottom.add(button);
		return bottom;
	}

	private void saveButtonTabInterpolationActionPerformed(ActionEvent event, 
			JButton button) {
		// TODO all values set?
		// all tabs set?
		// 	yes: disable button, close window
		// 	no: disable button, go to next tab
//		get
		button.setEnabled(false);
	}

	private void saveButtonTabTimestepActionPerformed(ActionEvent event, 
			JButton button) {
		// TODO all values set?
		// TODO disable button
		button.setEnabled(false);
	}

	private void saveButtonTabMoreActionPerformed(ActionEvent event, 
			JButton button) {
		// TODO all values set?
		// TODO disable button
		button.setEnabled(false);
	}
}
